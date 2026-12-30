#include "core/image.hpp"
#include "platform/graphics/graphicsapienum.hpp"
#include "platform/window/iwindowapi.hpp"
#include "platform/window/windowapienum.hpp"
#define GLFW_INCLUDE_VULKAN 1
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS 1
#define GLM_FORCE_DEPTH_ZERO_TO_ONE 1
#include "core/math/math.hpp"
#include <cstddef>
#include <glm/ext/matrix_transform.hpp>
#include "core/file.hpp"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>
#include "vulkan/vulkan.hpp"
#include "core/utilities.hpp"
#include "platform/graphics/vulkangraphicsapi.hpp"
#include "platform/graphics/igraphicsapi.hpp"
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_raii.hpp>
#include <iostream>
#include <GLFW/glfw3.h>
#include "core/math/spatial.hpp"
#undef max

#define qqq std::println("{}", std::source_location::current().line());

using namespace odin5::platform::graphics;

using vulkan_state_ref_t = vulkan::vulkan_state&;
using graphics_dynamic_info_ref_t = graphics_dynamic_info&;

namespace {
    static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT       severity,
                                                          vk::DebugUtilsMessageTypeFlagsEXT              type,
                                                          const vk::DebugUtilsMessengerCallbackDataEXT * pCallbackData,
                                                          void *                                         pUserData)
    {
      std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;
      odin5::util::no_op(severity, pUserData);
      return vk::False;
    }

    template <typename func>
    bool check_vk_validity_of(const std::vector<const char*>& arr0, const auto& arr1, func&& check) {
        bool any_not_found = false;
        for (const auto& a : arr0) {
            bool found = false;
            for (const auto& b : arr1) {
                int32_t result = check(b, a);
                if (result == 0) {
                    found = true;
                    break;
                }
            }
            odin5::util::error_if(!found, "unsupported extension");
            if (!found) {
                any_not_found = true;
            }
        }
        return !any_not_found;
    }

    void add_platform_specific_extensions(std::vector<const char*>& extensions) {
        if constexpr (odin5::platform::window::enm::active_window_api == odin5::platform::window::enm::window_api_identifiers::glfw) {
            uint32_t glfw_extension_count = 0;
            auto glfw_extensions_p = glfwGetRequiredInstanceExtensions(&glfw_extension_count);
            std::vector<const char*> glfw_extensions(glfw_extensions_p, glfw_extensions_p + glfw_extension_count);
            extensions.insert(extensions.end(), glfw_extensions.begin(), glfw_extensions.end());
        }
    }

    std::vector<const char*> create_vk_layers(vulkan_state_ref_t vk_state) {
        std::vector<const char*> layers;
        if constexpr (vulkan::vulkan_state::using_validation_layers) {
            layers.insert(layers.end(), vulkan::vulkan_state::validation_layers.begin(), vulkan::vulkan_state::validation_layers.end());
        }
        auto layer_props = vk_state.context.enumerateInstanceLayerProperties();
        check_vk_validity_of(layers, layer_props, [](const auto& a, const char* b){ return strcmp(a.layerName, b) == 0; });
	    return layers;
    }

    std::vector<const char*> create_vk_extensions(vulkan_state_ref_t vk_state) {
        std::vector<const char*> extensions;
        if constexpr (vulkan::vulkan_state::using_validation_layers) {
            extensions.push_back(vk::EXTDebugUtilsExtensionName);
        }
	    add_platform_specific_extensions(extensions);
        auto extension_props = vk_state.context.enumerateInstanceExtensionProperties();
        check_vk_validity_of(extensions, extension_props, [](const auto& a, const char* b){ return strcmp(a.extensionName, b) == 0; });
        return extensions;
    }

    void create_instance(vulkan_state_ref_t vk_state, graphics_create_info gci) {
        vk::ApplicationInfo app_info{
            .pApplicationName = gci.application_name.c_str(),
            .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
            .pEngineName = gci.engine_name.c_str(),
            .engineVersion = VK_MAKE_VERSION(1, 0, 0),
            .apiVersion = vk::ApiVersion14
        };

        std::vector<const char*> layers = create_vk_layers(vk_state);
        std::vector<const char*> extensions = create_vk_extensions(vk_state);

        vk::InstanceCreateInfo create_info{
            .pApplicationInfo = &app_info,
            .enabledLayerCount = static_cast<uint32_t>(layers.size()),
            .ppEnabledLayerNames = layers.data(),
            .enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
            .ppEnabledExtensionNames = extensions.data(),
        };

        vk_state.instance = vk_state.context.createInstance(create_info);
    }

    void create_debug_msgr(vulkan_state_ref_t vk_state) {
        if constexpr (vulkan::vulkan_state::using_validation_layers) {
            vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);
            vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation);
            vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{
                .messageSeverity = severityFlags,
                .messageType = messageTypeFlags,
                .pfnUserCallback = &debugCallback
            };
            vk_state.debug_msgr = vk_state.instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);
        }
    }

    bool physical_device_supports_queues(vk::PhysicalDevice physical_device) {
        auto queue_families = physical_device.getQueueFamilyProperties();
        bool supports_graphics = false;
        for (const auto& family : queue_families) {
            if ((family.queueFlags & vk::QueueFlagBits::eGraphics) != static_cast<vk::QueueFlags>(0))
            {
                supports_graphics = true;
                break;
            }
        }
        return (supports_graphics);
    }

    bool physical_device_supports_extensions(vk::PhysicalDevice physical_device) {
        std::vector<const char*> extensions = {
            vk::KHRSwapchainExtensionName
        };
        auto device_props = physical_device.enumerateDeviceExtensionProperties();
        bool supported = check_vk_validity_of(extensions, device_props, [](const auto& a, const char* b){ return strcmp(a.extensionName, b) == 0; });
        return supported;
    }

    bool physical_device_supports_features(vk::PhysicalDevice physical_device) {
        auto features = physical_device.template getFeatures2<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan11Features, vk::PhysicalDeviceVulkan13Features, vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();
        bool supports_required_features = features.template get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
                                          features.template get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
                                          features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState;
        return supports_required_features;
    }

    bool physical_device_supports_vk13(vk::PhysicalDevice physical_device) {
        return physical_device.getProperties().apiVersion >= vk::ApiVersion13;
    }

    bool physical_device_is_suitable(vk::PhysicalDevice physical_device) {
        return physical_device_supports_queues(physical_device) and physical_device_supports_extensions(physical_device) and physical_device_supports_features(physical_device) and physical_device_supports_vk13(physical_device);
    }

    int32_t rate_physical_device(vk::PhysicalDevice physical_device) {
        odin5::util::no_op(physical_device, []{ rate_physical_device({}); });
        return 9001; //ITS OVER 9000!!!
    }

    void pick_physical_device(vulkan_state_ref_t vk_state) {
        std::vector<vk::raii::PhysicalDevice> physical_devices = vk_state.instance.enumeratePhysicalDevices();
        if (physical_devices.empty()) {
            odin5::util::throw_except<std::runtime_error>("no gpus detected by vulkan");
        }
        uint32_t selection_idx = 0;
        for (auto& physical_device : physical_devices)
        {
            bool suitable = physical_device_is_suitable(physical_device);
            if (suitable) {
                break;
            }
            selection_idx++;
        }

        if (selection_idx == physical_devices.size()) {
            odin5::util::throw_except<std::runtime_error>("no suitable gpu detected by vulkan");
        }

        vk_state.physical_device = std::move(physical_devices[selection_idx]);
    }

    void create_surface_khr(vulkan_state_ref_t vk_state, odin5::platform::window::active_window_api& window_api, vulkan::surface& sf) {
        if constexpr (odin5::platform::window::enm::active_window_api == odin5::platform::window::enm::window_api_identifiers::glfw) {
            VkSurfaceKHR c_surface; // Youre gonna make me touch the C api for this?!
            if (glfwCreateWindowSurface(*vk_state.instance, window_api.get_glfw_native_window_t(sf.wn_key).ptr, nullptr, &c_surface) != VK_SUCCESS) {
                odin5::util::throw_except<std::runtime_error>("failed to create window surface for vulkan");
            }
            sf.surface_khr = vk::raii::SurfaceKHR(vk_state.instance, c_surface); // Why does instance not have a method for this!!!
        }
    }

    uint32_t logical_device_graphics_and_present_idx(vulkan_state_ref_t vk_state, const std::vector<vk::QueueFamilyProperties>& queue_family_properties) {
        uint32_t queue_idx = UINT32_MAX;
        odin5::util::func_ptr_t<bool, vulkan_state_ref_t, uint32_t> predicate;
        if constexpr (odin5::platform::window::enm::active_window_api == odin5::platform::window::enm::window_api_identifiers::glfw) {
            auto p = [](vulkan_state_ref_t vk_state, uint32_t family)->bool{ return glfwGetPhysicalDevicePresentationSupport(*vk_state.instance, *vk_state.physical_device, family); };
            predicate = p;
        }

        for (uint32_t qfp_idx = 0; qfp_idx < queue_family_properties.size(); qfp_idx++)
        {
            if ((queue_family_properties[qfp_idx].queueFlags & vk::QueueFlagBits::eGraphics) && predicate(vk_state, qfp_idx)) {
              // found a queue family that supports both graphics and present
                queue_idx = qfp_idx;
                break;
            }
        }
        return queue_idx;
    }

    void create_logical_device(vulkan_state_ref_t vk_state) {
        std::vector<vk::QueueFamilyProperties> queue_family_properties = vk_state.physical_device.getQueueFamilyProperties();

        vk_state.queue_idx = logical_device_graphics_and_present_idx(vk_state, queue_family_properties);
        if (vk_state.queue_idx == UINT32_MAX) {
            odin5::util::throw_except<std::runtime_error>("could not find a queue for both graphics and present");
        }

        vk::PhysicalDeviceFeatures device_features;
        odin5::util::no_op(device_features);

        using vk_struct_chain = vk::StructureChain<vk::PhysicalDeviceFeatures2,
            vk::PhysicalDeviceVulkan11Features,
            vk::PhysicalDeviceVulkan12Features,
            vk::PhysicalDeviceVulkan13Features,
            vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>;
        vk_struct_chain feature_chain = {
            {.features = {.samplerAnisotropy = true, .shaderSampledImageArrayDynamicIndexing = true}},
            {.shaderDrawParameters = true},
            {.descriptorBindingPartiallyBound = true, .runtimeDescriptorArray = true},
            {.synchronization2 = true, .dynamicRendering = true},
            {.extendedDynamicState = true}
        };

        std::vector<const char*> required_device_extensions = {
            vk::KHRSwapchainExtensionName
        };

        float queue_priority = 0.5f;
        vk::DeviceQueueCreateInfo device_queue_create_info {
            .queueFamilyIndex = vk_state.queue_idx,
            .queueCount = 1,
            .pQueuePriorities = &queue_priority,
        };

        vk::DeviceCreateInfo device_create_info {
            .pNext = &feature_chain.get<vk::PhysicalDeviceFeatures2>(),
            .queueCreateInfoCount = 1,
            .pQueueCreateInfos = &device_queue_create_info,
            .enabledExtensionCount = static_cast<uint32_t>(required_device_extensions.size()),
            .ppEnabledExtensionNames = required_device_extensions.data(),
        };

        vk_state.device = vk_state.physical_device.createDevice(device_create_info);
        vk_state.queue = vk::raii::Queue(vk_state.device, vk_state.queue_idx, 0);
    }

    vk::SurfaceFormatKHR choose_swap_surface_format(const std::vector<vk::SurfaceFormatKHR>& available_formats) {
        if (available_formats.empty()) {
            odin5::util::throw_except<std::out_of_range>("empty available_formats for swapchain");
        }
        const auto format_it = std::ranges::find_if(available_formats,
            [](const auto& format) {
                return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear;
            }
        );
        return format_it != available_formats.end() ? *format_it : available_formats[0];
    }

    vk::PresentModeKHR choose_swap_present_mode(const std::vector<vk::PresentModeKHR>& available_present_modes) {
        const auto ret = std::ranges::any_of(available_present_modes,
            [](const auto& present_mode) {
                return vk::PresentModeKHR::eMailbox == present_mode;
            }
        ) ? vk::PresentModeKHR::eMailbox : vk::PresentModeKHR::eFifo;
        return ret;
    }

    vk::Extent2D choose_swap_extent(const vk::SurfaceCapabilitiesKHR& capabilities, odin5::platform::window::active_window_api& window_api, vulkan::surface& sf) {
        if (capabilities.currentExtent.width != UINT32_MAX) {
            return capabilities.currentExtent;
        }
        int width, height;
        if constexpr (odin5::platform::window::enm::active_window_api == odin5::platform::window::enm::window_api_identifiers::glfw) {
            glfwGetFramebufferSize(window_api.get_glfw_native_window_t(sf.wn_key).ptr, &width, &height);
        }

        return {
            std::clamp<uint32_t>(static_cast<uint32_t>(width), capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
            std::clamp<uint32_t>(static_cast<uint32_t>(height), capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
        };
    }

    uint32_t choose_swap_min_image_count(const vk::SurfaceCapabilitiesKHR& surface_capabilities) {
        auto minImageCount = std::max(3u, surface_capabilities.minImageCount);
        if ((0 < surface_capabilities.maxImageCount) && (surface_capabilities.maxImageCount < minImageCount)) {
            minImageCount = surface_capabilities.maxImageCount;
        }
        return minImageCount;
    }

    void create_swap_chain_format(vulkan_state_ref_t vk_state, vulkan::surface& sf) {
        std::vector<vk::SurfaceFormatKHR> available_formats = vk_state.physical_device.getSurfaceFormatsKHR(*sf.surface_khr);
        vk_state.swap_chain_format = choose_swap_surface_format(available_formats);
    }

    template <bool recreate_swapchain = false>
    void create_swapchain(vulkan_state_ref_t vk_state, odin5::platform::window::active_window_api& window_api, vulkan::surface& sf) {
        vk::SurfaceCapabilitiesKHR surface_capabilities = vk_state.physical_device.getSurfaceCapabilitiesKHR(*sf.surface_khr);
        std::vector<vk::PresentModeKHR> available_present_modes = vk_state.physical_device.getSurfacePresentModesKHR(*sf.surface_khr);

        sf.swap_chain_extent = choose_swap_extent(surface_capabilities, window_api, sf);

        if (sf.swap_chain_extent.width == 0u or sf.swap_chain_extent.height == 0u) {
            return;
        }

        uint32_t min_image_count = choose_swap_min_image_count(surface_capabilities);
        vk::PresentModeKHR swap_chain_present_mode = choose_swap_present_mode(available_present_modes);

        vk::SwapchainCreateInfoKHR swap_chain_create_info{
            .surface          = *sf.surface_khr,
            .minImageCount    = min_image_count,
            .imageFormat      = vk_state.swap_chain_format.format,
            .imageColorSpace  = vk_state.swap_chain_format.colorSpace,
            .imageExtent      = sf.swap_chain_extent,
            .imageArrayLayers = 1,
            .imageUsage       = vk::ImageUsageFlagBits::eColorAttachment,
            .imageSharingMode = vk::SharingMode::eExclusive,
            .preTransform     = surface_capabilities.currentTransform,
            .compositeAlpha   = vk::CompositeAlphaFlagBitsKHR::eOpaque,
            .presentMode      = swap_chain_present_mode,
            .clipped          = true
        };

        if constexpr (recreate_swapchain) {
            vk::raii::SwapchainKHR old_swapchain = std::move(sf.swap_chain);
            swap_chain_create_info.oldSwapchain = *old_swapchain;
            sf.swap_chain = vk_state.device.createSwapchainKHR(swap_chain_create_info);
        }
        else {
            swap_chain_create_info.oldSwapchain = nullptr;
            sf.swap_chain = vk_state.device.createSwapchainKHR(swap_chain_create_info);
        }

        sf.swap_chain_images = sf.swap_chain.getImages();

    }

    template <bool recreate_swapchain = false>
    void create_image_views(vulkan_state_ref_t vk_state, vulkan::surface& sf) {
        vk::ImageViewCreateInfo image_view_create_info{
            .viewType = vk::ImageViewType::e2D,
            .format = vk_state.swap_chain_format.format,
            .subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 },
        };

        if constexpr (recreate_swapchain) {
            sf.swap_chain_image_views.clear();
        }
        for (auto& image : sf.swap_chain_images) {
            image_view_create_info.image = image;
             sf.swap_chain_image_views.emplace_back(vk_state.device, image_view_create_info);
        }

    }

    vk::Format find_supported_format(vulkan_state_ref_t vk_state, const std::vector<vk::Format>& candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features) {
        for (const auto format : candidates) {
            vk::FormatProperties props = vk_state.physical_device.getFormatProperties(format);
            if (((tiling == vk::ImageTiling::eLinear) && ((props.linearTilingFeatures & features) == features)) || ((tiling == vk::ImageTiling::eOptimal) && ((props.optimalTilingFeatures & features) == features))) {
                return format;
            }
        }
        odin5::util::throw_except<std::runtime_error>("no supported group found");
        return {};
    }

    void create_depth_resources(vulkan_state_ref_t vk_state, vulkan::surface& sf) {
        vk::Format depth_format = find_supported_format(vk_state, {vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint}, vk::ImageTiling::eOptimal, vk::FormatFeatureFlagBits::eDepthStencilAttachment);
        sf.depth_image_view = nullptr;

        vulkan::gpu_image image{vk_state, {
            .image_type = vk::ImageType::e2D,
            .format = depth_format,
            .tiling = vk::ImageTiling::eOptimal,
            .usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
            .properties = vk::MemoryPropertyFlagBits::eDeviceLocal,
            .width = sf.swap_chain_extent.width,
            .height = sf.swap_chain_extent.height
        }};

        sf.depth_image = std::move(image);
        sf.depth_image_memory = vk::raii::DeviceMemory(vk_state.device, sf.depth_image.alloc_info);
        sf.depth_image->bindMemory(*sf.depth_image_memory, 0);

        sf.depth_image_view = vk::raii::ImageView(vk_state.device, vk::ImageViewCreateInfo{
            .image = *sf.depth_image,
            .viewType = vk::ImageViewType::e2D,
            .format = depth_format,
            .subresourceRange = {vk::ImageAspectFlagBits::eDepth, 0, 1, 0, 1}
        });
    }

    void recreate_swapchain(vulkan_state_ref_t vk_state, odin5::platform::window::active_window_api& window_api, vulkan::surface& sf) {
        vk_state.device.waitIdle();
        create_swapchain<true>(vk_state, window_api, sf);
        create_image_views<true>(vk_state, sf);
        create_depth_resources(vk_state, sf);
    }

    void create_descriptor_set_layouts(vulkan_state_ref_t vk_state) {
        vk::DescriptorSetLayoutBinding frame_binding{.binding = 0, .descriptorType = vk::DescriptorType::eUniformBuffer, .descriptorCount = 1, .stageFlags = vk::ShaderStageFlagBits::eVertex};
        vk::DescriptorSetLayoutBinding texture_binding{.binding = 0, .descriptorType = vk::DescriptorType::eCombinedImageSampler, .descriptorCount = odin5::platform::graphics::enm::max_texture_count, .stageFlags = vk::ShaderStageFlagBits::eFragment};
        vk_state.frame_descriptor_set_layout = vk_state.device.createDescriptorSetLayout({.bindingCount = 1, .pBindings = &frame_binding});
        vk::DescriptorBindingFlags texture_flags = vk::DescriptorBindingFlagBits::ePartiallyBound;
        vk::DescriptorSetLayoutBindingFlagsCreateInfo flags_info{.bindingCount = 1, .pBindingFlags = &texture_flags};
        vk_state.texture_descriptor_set_layout = vk_state.device.createDescriptorSetLayout({.pNext = &flags_info, .bindingCount = 1, .pBindings = &texture_binding});
    }

    vk::raii::ShaderModule create_shader_module(vulkan_state_ref_t vk_state, const std::vector<uint8_t>& bytecode) {
        vk::ShaderModuleCreateInfo create_info{
            .codeSize = bytecode.size() * sizeof(uint8_t),
            .pCode = reinterpret_cast<const uint32_t*>(bytecode.data())
        };
        return vk_state.device.createShaderModule(create_info);
    }

    void create_graphics_pipeline(vulkan_state_ref_t vk_state) {
        vk::raii::ShaderModule shader = create_shader_module(vk_state, odin5::file::read("./shaders/main.spv"));
        vk::PipelineShaderStageCreateInfo vert_shader_stage_info {
            .stage = vk::ShaderStageFlagBits::eVertex,
            .module = shader,
            .pName = "vert_main"
        };
        vk::PipelineShaderStageCreateInfo frag_shader_stage_info {
            .stage = vk::ShaderStageFlagBits::eFragment,
            .module = shader,
            .pName = "frag_main"
        };
        vk::PipelineShaderStageCreateInfo shader_stages[] = {vert_shader_stage_info, frag_shader_stage_info};

        vk::PipelineVertexInputStateCreateInfo vertex_input_info {
            .vertexBindingDescriptionCount = 1,
            .pVertexBindingDescriptions = &vulkan::vertex_binding_description,
            .vertexAttributeDescriptionCount = static_cast<uint32_t>(vulkan::vertex_attribute_descriptions.size()),
            .pVertexAttributeDescriptions = vulkan::vertex_attribute_descriptions.data(),
        };

        vk::PipelineInputAssemblyStateCreateInfo input_assembly{
            .topology = vk::PrimitiveTopology::eTriangleList
        };

        vk::Viewport viewport{
            0.0f, 0.0f,
            1.f, 1.f,
            0.0f, 1.0f
        };

        vk::Rect2D scissor{
            vk::Offset2D{ 0, 0 },
            vk::Extent2D{ 1, 1 }
        };

        std::vector<vk::DynamicState> dynamic_states {vk::DynamicState::eViewport, vk::DynamicState::eScissor};
        vk::PipelineDynamicStateCreateInfo dynamic_state {
            .dynamicStateCount = static_cast<uint32_t>(dynamic_states.size()),
            .pDynamicStates = dynamic_states.data()
        };

        vk::PipelineViewportStateCreateInfo viewport_state {
            .viewportCount = 1,
            .pViewports = &viewport,
            .scissorCount = 1,
            .pScissors = &scissor,
        };

        vk::PipelineRasterizationStateCreateInfo rasterizer {
            .depthClampEnable = vk::False,
            .rasterizerDiscardEnable = vk::False,
            .polygonMode = vk::PolygonMode::eFill,
            .cullMode = vk::CullModeFlagBits::eFront,
            .frontFace = vk::FrontFace::eClockwise,
            .depthBiasEnable = vk::False,
            .lineWidth = 1.0f
        };

        vk::PipelineMultisampleStateCreateInfo multisampling {
            .rasterizationSamples = vk::SampleCountFlagBits::e1,
            .sampleShadingEnable = vk::False
        };

        vk::PipelineColorBlendAttachmentState color_blend_attachment{
            .blendEnable         = vk::True,
            .srcColorBlendFactor = vk::BlendFactor::eSrcAlpha,
            .dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
            .colorBlendOp        = vk::BlendOp::eAdd,
            .srcAlphaBlendFactor = vk::BlendFactor::eOne,
            .dstAlphaBlendFactor = vk::BlendFactor::eZero,
            .alphaBlendOp        = vk::BlendOp::eAdd,
            .colorWriteMask      = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
        };

        vk::PipelineColorBlendStateCreateInfo color_blending{
            .logicOpEnable = vk::False,
            .logicOp = vk::LogicOp::eCopy,
            .attachmentCount = 1,
            .pAttachments = &color_blend_attachment
        };

        std::array<vk::DescriptorSetLayout, 2> layouts{
            vk_state.frame_descriptor_set_layout,
            vk_state.texture_descriptor_set_layout
        };

        vk::PushConstantRange push_constant_range{
            vk::ShaderStageFlagBits::eAll,
            0,
            sizeof(vulkan::push_constants)
        };

        vk::PipelineDepthStencilStateCreateInfo depth_stencil{
            .depthTestEnable       = vk::True,
            .depthWriteEnable      = vk::True,
            .depthCompareOp        = vk::CompareOp::eLess,
            .depthBoundsTestEnable = vk::False,
            .stencilTestEnable     = vk::False
        };

        vk::PipelineLayoutCreateInfo pipeline_layout_info{
            .setLayoutCount = static_cast<uint32_t>(layouts.size()),
            .pSetLayouts = layouts.data(),
            .pushConstantRangeCount = 1,
            .pPushConstantRanges = &push_constant_range
        };

        vk_state.pipeline_layout = vk_state.device.createPipelineLayout(pipeline_layout_info);

        vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipeline_create_info_chain {
            {
                .stageCount          = 2,
                .pStages             = shader_stages,
                .pVertexInputState   = &vertex_input_info,
                .pInputAssemblyState = &input_assembly,
                .pViewportState      = &viewport_state,
                .pRasterizationState = &rasterizer,
                .pMultisampleState   = &multisampling,
                .pDepthStencilState  = &depth_stencil,
                .pColorBlendState    = &color_blending,
                .pDynamicState       = &dynamic_state,
                .layout              = vk_state.pipeline_layout,
                .renderPass          = nullptr,
            },
            {
                .colorAttachmentCount = 1,
                .pColorAttachmentFormats = &vk_state.swap_chain_format.format,
                .depthAttachmentFormat = find_supported_format(vk_state, {vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint}, vk::ImageTiling::eOptimal, vk::FormatFeatureFlagBits::eDepthStencilAttachment)
            },
        };

        vk_state.graphics_pipeline = vk_state.device.createGraphicsPipeline(std::nullptr_t{}, pipeline_create_info_chain.get<vk::GraphicsPipelineCreateInfo>());
    }

    uint32_t find_memory_type(vulkan_state_ref_t vk_state, uint32_t type_filter, vk::MemoryPropertyFlags properties) {
        vk::PhysicalDeviceMemoryProperties mem_props = vk_state.physical_device.getMemoryProperties();
        for (uint32_t i {0}; i < mem_props.memoryTypeCount; i++) {
            if ( (type_filter & (1 << i)) and (mem_props.memoryTypes[i].propertyFlags & properties) == properties ) {
                return i;
            }
        }
        odin5::util::throw_except<std::runtime_error>("unable to find suitable memory type");
        return 0;
    }

    void create_memory_managers(vulkan_state_ref_t vk_state) {
        vk_state.memory_manager = vulkan::gpu_memory_manager{vk_state};
        vk_state.resource_manager = vulkan::gpu_resource_manager{vk_state};
    }

    void create_descriptor_pool(vulkan_state_ref_t vk_state) {
        std::array<vk::DescriptorPoolSize, 2> pool_size {
            vk::DescriptorPoolSize{.type = vk::DescriptorType::eUniformBuffer, .descriptorCount = vulkan::FIF * odin5::platform::window::enm::max_window_count},
            vk::DescriptorPoolSize{.type = vk::DescriptorType::eCombinedImageSampler, .descriptorCount = odin5::platform::graphics::enm::max_texture_count}

        };
        vk::DescriptorPoolCreateInfo pool_info { .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet, .maxSets = vulkan::FIF * odin5::platform::window::enm::max_window_count + 1, .poolSizeCount = static_cast<uint32_t>(pool_size.size()), .pPoolSizes = pool_size.data() };
        vk_state.descriptor_pool = vk_state.device.createDescriptorPool(pool_info);
    }

    void create_texture_descriptor_set(vulkan_state_ref_t vk_state) {
        vk::DescriptorSetAllocateInfo alloc_info_0{
            .descriptorPool = *vk_state.descriptor_pool,
            .descriptorSetCount = 1,
            .pSetLayouts = &*vk_state.texture_descriptor_set_layout
        };

        vk_state.texture_descriptor_set = std::move(vk_state.device.allocateDescriptorSets(alloc_info_0)[0]);
    }

    void create_frame_descriptor_sets(vulkan_state_ref_t vk_state, vulkan::surface& sf) {
        std::vector<vk::DescriptorSetLayout> layouts(vulkan::FIF, *vk_state.frame_descriptor_set_layout);
        vk::DescriptorSetAllocateInfo alloc_info_1 { .descriptorPool = *vk_state.descriptor_pool, .descriptorSetCount = static_cast<uint32_t>(layouts.size()), .pSetLayouts = layouts.data()};

        auto desc_sets = vk_state.device.allocateDescriptorSets(alloc_info_1);
        for (size_t i {0}; i < vulkan::FIF; i++) {
            sf.descriptor_sets[i] = std::move(desc_sets[i]);
            vk::DescriptorBufferInfo buffer_info {
                .buffer = *sf.uniform_buffer.query_buffer_at(static_cast<int32_t>(i)),
                .offset = 0,
                .range = sizeof(vulkan::uniform_buffer_object)
            };

            vk::WriteDescriptorSet descriptor_write {
                .dstSet = sf.descriptor_sets[i],
                .dstBinding = 0,
                .dstArrayElement = 0,
                .descriptorCount = 1,
                .descriptorType = vk::DescriptorType::eUniformBuffer,
                .pBufferInfo = &buffer_info
            };

            vk_state.device.updateDescriptorSets(descriptor_write, {});
        }
    }

    void create_samplers(vulkan_state_ref_t vk_state) {
        vk::PhysicalDeviceProperties properties = vk_state.physical_device.getProperties();

        vk::SamplerCreateInfo sampler_create_info{
            .magFilter = vk::Filter::eLinear,
            .minFilter = vk::Filter::eLinear,
            .mipmapMode = vk::SamplerMipmapMode::eLinear,
            .addressModeU = vk::SamplerAddressMode::eRepeat,
            .addressModeV = vk::SamplerAddressMode::eRepeat,
            .addressModeW = vk::SamplerAddressMode::eRepeat,
            .anisotropyEnable = vk::True,
            .maxAnisotropy = properties.limits.maxSamplerAnisotropy,
            .compareEnable = vk::False,
            .compareOp = vk::CompareOp::eAlways,
            .borderColor = vk::BorderColor::eIntOpaqueBlack,
            .unnormalizedCoordinates = vk::False
        };

        sampler_create_info.mipLodBias = 0.0f;
        sampler_create_info.minLod = 0.0f;
        sampler_create_info.maxLod = 0.0f;

        vk_state.sampler = vk::raii::Sampler(vk_state.device, sampler_create_info);
    }

    vk::raii::CommandBuffer begin_single_time_commands(vulkan_state_ref_t vk_state) {
        vk::CommandBufferAllocateInfo alloc_info{
            .commandPool = vk_state.command_pool,
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = 1
        };

        vk::raii::CommandBuffer command =
            std::move(vk_state.device.allocateCommandBuffers(alloc_info).front());

        command.begin({
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit
        });
        return command;
    }

    void end_single_time_commands(vulkan_state_ref_t vk_state, vk::raii::CommandBuffer&& command)
    {
      command.end();
      vk::SubmitInfo submit_info{.commandBufferCount = 1, .pCommandBuffers = &*command};
      vk_state.queue.submit(submit_info, nullptr);
      vk_state.queue.waitIdle();
    }

    void copy_buffer(vulkan_state_ref_t vk_state, vulkan::gpu_buffer& src, vulkan::gpu_buffer& dst, vk::DeviceSize size) {
        auto command_copy_buffer = begin_single_time_commands(vk_state);
        command_copy_buffer.copyBuffer(*src, *dst, vk::BufferCopy{0, 0, size});
        end_single_time_commands(vk_state, std::move(command_copy_buffer));
    }

    void transition_image_layout(vk::raii::CommandBuffer& command, vulkan::gpu_image& img, vk::ImageLayout old_layout, vk::ImageLayout new_layout) {
        auto& vk_image = img.vk_image;
        vk::ImageMemoryBarrier barrier{
            .oldLayout = old_layout,
            .newLayout = new_layout,
            .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
            .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
            .image = vk_image,
            .subresourceRange = {.aspectMask = vk::ImageAspectFlagBits::eColor, .levelCount = 1, .layerCount = 1}
        };

        vk::PipelineStageFlags src_stage;
		vk::PipelineStageFlags dst_stage;

		if (old_layout == vk::ImageLayout::eUndefined && new_layout == vk::ImageLayout::eTransferDstOptimal)
		{
			barrier.srcAccessMask = {};
			barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

			src_stage = vk::PipelineStageFlagBits::eTopOfPipe;
			dst_stage = vk::PipelineStageFlagBits::eTransfer;
		}
		else if (old_layout == vk::ImageLayout::eTransferDstOptimal && new_layout == vk::ImageLayout::eShaderReadOnlyOptimal)
		{
			barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
			barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

			src_stage = vk::PipelineStageFlagBits::eTransfer;
			dst_stage = vk::PipelineStageFlagBits::eFragmentShader;
		}
		else
		{
			throw std::invalid_argument("unsupported layout transition!");
		}

        command.pipelineBarrier(src_stage, dst_stage, {}, {}, {}, barrier);
    }

    void copy_buffer_to_image(vk::raii::CommandBuffer& command, vulkan::gpu_buffer& src, vulkan::gpu_image& dst) {
        vk::BufferImageCopy region{
            .bufferOffset      = 0,
            .bufferRowLength   = 0,
            .bufferImageHeight = 0,
            .imageSubresource  = {.aspectMask = vk::ImageAspectFlagBits::eColor, .mipLevel = 0, .baseArrayLayer = 0, .layerCount = 1},
            .imageOffset       = {0, 0, 0},
            .imageExtent       = {static_cast<uint32_t>(dst.width), static_cast<uint32_t>(dst.height), 1}
        };
        command.copyBufferToImage(*src, *dst, vk::ImageLayout::eTransferDstOptimal, region);
    }

    void create_command_pool(vulkan_state_ref_t vk_state) {
        vk::CommandPoolCreateInfo pool_info {
            .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
            .queueFamilyIndex = vk_state.queue_idx,
        };
        vk_state.command_pool = vk_state.device.createCommandPool(pool_info);
    }

    void create_command_buffers(vulkan_state_ref_t vk_state, vulkan::surface& sf) {
        vk::CommandBufferAllocateInfo alloc_info{
            .commandPool = vk_state.command_pool,
            .level = vk::CommandBufferLevel::ePrimary,
            .commandBufferCount = vulkan::FIF
        };
        auto buffers = vk::raii::CommandBuffers(vk_state.device, alloc_info);
        for (size_t i = 0; i < vulkan::FIF; i++) {
             sf.command_buffers[i] = std::move(buffers[i]);
        }
    }

    void create_synchronization_objects(vulkan_state_ref_t vk_state, vulkan::surface& sf) {
        for (size_t i = 0; i < sf.swap_chain_images.size(); i++) {
            sf.render_finished_semaphores.emplace_back(vk::raii::Semaphore(vk_state.device, vk::SemaphoreCreateInfo()));
        }
        for (size_t i = 0; i < vulkan::FIF; i++) {
            sf.present_complete_semaphores[i] = vk::raii::Semaphore(vk_state.device, vk::SemaphoreCreateInfo{});
            sf.flight_fences[i] = vk::raii::Fence(vk_state.device, {.flags = vk::FenceCreateFlagBits::eSignaled});
        }

    }

    void transition_image_layout(vulkan::surface& sf, vk::Image img,
	    vk::ImageLayout old_layout, vk::ImageLayout new_layout,
	    vk::AccessFlags2 src_access_mask, vk::AccessFlags2 dst_access_mask,
	    vk::PipelineStageFlags2 src_stage_mask, vk::PipelineStageFlags2 dst_stage_mask,
		vk::ImageAspectFlags image_aspect_flags) {
		vk::ImageMemoryBarrier2 barrier {
		    .srcStageMask = src_stage_mask,
            .srcAccessMask = src_access_mask,
            .dstStageMask = dst_stage_mask,
            .dstAccessMask = dst_access_mask,
            .oldLayout = old_layout,
            .newLayout = new_layout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = img,
            .subresourceRange {
                .aspectMask     = image_aspect_flags,
                .baseMipLevel   = 0,
		        .levelCount     = 1,
		        .baseArrayLayer = 0,
		        .layerCount     = 1
            }
		};
        vk::DependencyInfo dependency_info {
            .dependencyFlags = {},
		    .imageMemoryBarrierCount = 1,
		    .pImageMemoryBarriers = &barrier
        };
        sf.command_buffers[sf.frame_index].pipelineBarrier2(dependency_info);
    }

    void record_command_buffer(vulkan_state_ref_t vk_state, vulkan::surface& sf, draw_3d_submit_info_constref_t draw_info) {
        auto& command_buffer = sf.command_buffers[sf.frame_index];
        command_buffer.begin({});

        transition_image_layout(
            sf, sf.swap_chain_images[sf.image_index],
            vk::ImageLayout::eUndefined, vk::ImageLayout::eColorAttachmentOptimal,
            {}, vk::AccessFlagBits2::eColorAttachmentWrite,
            vk::PipelineStageFlagBits2::eColorAttachmentOutput, vk::PipelineStageFlagBits2::eColorAttachmentOutput, vk::ImageAspectFlagBits::eColor
        );
        transition_image_layout(
            sf, *sf.depth_image,
            vk::ImageLayout::eUndefined, vk::ImageLayout::eDepthAttachmentOptimal,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
            vk::ImageAspectFlagBits::eDepth);

        vk::ClearValue clear_color = vk::ClearColorValue(sf.dynamic_info.clear_color.x, sf.dynamic_info.clear_color.y, sf.dynamic_info.clear_color.z, sf.dynamic_info.clear_color.w);
        vk::ClearValue clear_depth = vk::ClearDepthStencilValue(1.0f, 0);
        vk::RenderingAttachmentInfo attachment_info {
            .imageView   = sf.swap_chain_image_views[sf.image_index],
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp      = vk::AttachmentLoadOp::eClear,
            .storeOp     = vk::AttachmentStoreOp::eStore,
            .clearValue  = clear_color
        };
        vk::RenderingAttachmentInfo depth_attachment_info = {
            .imageView   = sf.depth_image_view,
            .imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
            .loadOp      = vk::AttachmentLoadOp::eClear,
            .storeOp     = vk::AttachmentStoreOp::eDontCare,
            .clearValue  = clear_depth};

        vk::RenderingInfo rendering_info {
            .renderArea = {.offset = {0, 0}, .extent = sf.swap_chain_extent},
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &attachment_info,
            .pDepthAttachment = &depth_attachment_info
        };

        command_buffer.beginRendering(rendering_info);

        command_buffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *vk_state.graphics_pipeline);

        command_buffer.setViewport(0, vk::Viewport(sf.dynamic_info.viewport.x, sf.dynamic_info.viewport.y + sf.dynamic_info.viewport.w, sf.dynamic_info.viewport.z, -sf.dynamic_info.viewport.w, 0.0f, 1.0f));
        command_buffer.setScissor(0, vk::Rect2D(vk::Offset2D(static_cast<int32_t>(sf.dynamic_info.scissor.x), static_cast<int32_t>(sf.dynamic_info.scissor.y)), vk::Extent2D(static_cast<uint32_t>(sf.dynamic_info.scissor.z), static_cast<uint32_t>(sf.dynamic_info.scissor.w))));

        std::array<vk::DescriptorSet, 2> descriptor_sets{*sf.descriptor_sets[sf.frame_index], *vk_state.texture_descriptor_set};
        command_buffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *vk_state.pipeline_layout, 0, descriptor_sets, nullptr);

        for (auto& draw : draw_info) {
            auto& mesh_buffer_keys = vk_state.resource_manager.meshes[draw.mesh_idx];
            auto& vertex_buffer = vk_state.memory_manager.find_in_memory(mesh_buffer_keys.vertex_buffer_accessor);
            auto& index_buffer = vk_state.memory_manager.find_in_memory(mesh_buffer_keys.index_buffer_accessor);
            auto& image_buffer_keys = vk_state.resource_manager.images[draw.image_idx];
            uint32_t texture_index = image_buffer_keys.descriptor_texture_index;

            vulkan::push_constants push_constants{texture_index, draw.transform, draw.tint};

            command_buffer.bindVertexBuffers(0, *vertex_buffer, {0});
            command_buffer.bindIndexBuffer(*index_buffer, 0, vk::IndexType::eUint32);
            command_buffer.pushConstants(
                *vk_state.pipeline_layout,
                vk::ShaderStageFlagBits::eAll,
                0,
                sizeof(vulkan::push_constants),
                &push_constants
            );

            command_buffer.drawIndexed(static_cast<uint32_t>(index_buffer.element_count), 1, 0, 0, 0);
        }

        command_buffer.endRendering();

        transition_image_layout(
            sf, sf.swap_chain_images[sf.image_index],
            vk::ImageLayout::eColorAttachmentOptimal, vk::ImageLayout::ePresentSrcKHR,
            vk::AccessFlagBits2::eColorAttachmentWrite, {},
            vk::PipelineStageFlagBits2::eColorAttachmentOutput, vk::PipelineStageFlagBits2::eBottomOfPipe, vk::ImageAspectFlagBits::eColor
        );

        command_buffer.end();
    }

    void draw_frame(vulkan_state_ref_t vk_state, vulkan::surface& sf, draw_3d_submit_info_constref_t draw_info) {
        auto& fence = sf.flight_fences[sf.frame_index];
        auto fence_result = vk_state.device.waitForFences(*fence, vk::True, UINT64_MAX);
        if (fence_result != vk::Result::eSuccess) {
            odin5::util::throw_except<std::runtime_error>("failed to wait for fence");
        }
        vk_state.device.resetFences(*fence);

        auto [result, img_idx] = sf.swap_chain.acquireNextImage(UINT64_MAX, *sf.present_complete_semaphores[sf.frame_index], nullptr);
        sf.image_index = img_idx;
        if (result != vk::Result::eSuccess and result != vk::Result::eSuboptimalKHR) {
            return;
        }

        vulkan::uniform_buffer_object ubo{
            .view = sf.dynamic_info.view_3d,
            .proj = sf.dynamic_info.proj_3d,
        };
        sf.uniform_buffer.write_into_memory_at(static_cast<int32_t>(sf.frame_index), ubo);
        sf.command_buffers[sf.frame_index].reset();
        record_command_buffer(vk_state, sf, draw_info);

        vk::PipelineStageFlags wait_destination_stage_mask{vk::PipelineStageFlagBits::eColorAttachmentOutput};
        const vk::SubmitInfo submit_info {
            .waitSemaphoreCount   = 1,
            .pWaitSemaphores      = &*sf.present_complete_semaphores[sf.frame_index],
            .pWaitDstStageMask    = &wait_destination_stage_mask,
            .commandBufferCount   = 1,
            .pCommandBuffers      = &*sf.command_buffers[sf.frame_index],
            .signalSemaphoreCount = 1,
            .pSignalSemaphores    = &*sf.render_finished_semaphores[sf.image_index]
        };

        vk_state.queue.submit(submit_info, *fence);

        const vk::PresentInfoKHR present_info_KHR {
            .waitSemaphoreCount = 1,
            .pWaitSemaphores    = &*sf.render_finished_semaphores[sf.image_index],
            .swapchainCount     = 1,
            .pSwapchains        = &*sf.swap_chain,
            .pImageIndices      = &sf.image_index
        };

        result = vk_state.queue.presentKHR(present_info_KHR);

        sf.frame_index = (sf.frame_index + 1) % vulkan::FIF;
    }

}

vulkan::gpu_buffer::gpu_buffer(vulkan_state_ref_t vk_state, const gpu_buffer_create_info& gbci) :
buffer_info({
    .size = gbci.byte_size,
    .usage = gbci.usage,
    .sharingMode = vk::SharingMode::eExclusive
}),
vk_buffer(vk_state.device.createBuffer(buffer_info)),
mem_reqs(vk_buffer.getMemoryRequirements()),
alloc_info({
    .allocationSize = mem_reqs.size,
    .memoryTypeIndex = find_memory_type(vk_state, mem_reqs.memoryTypeBits, gbci.properties)
}),
byte_size(static_cast<int32_t>(gbci.byte_size)),
element_count(gbci.element_count),
data(gbci.data)
{}

vulkan::gpu_image::gpu_image(vulkan_state_ref_t vk_state, const gpu_image_create_info& gici) {
    image_info = {
        .imageType = gici.image_type,
        .format = gici.format,
        .extent = {gici.width, gici.height, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = vk::SampleCountFlagBits::e1,
        .tiling = gici.tiling,
        .usage = gici.usage,
        .sharingMode = vk::SharingMode::eExclusive
    };
    vk_image = vk::raii::Image(vk_state.device, image_info);
    mem_reqs = vk_image.getMemoryRequirements();
    alloc_info = {
        .allocationSize = mem_reqs.size,
        .memoryTypeIndex = find_memory_type(vk_state, mem_reqs.memoryTypeBits, gici.properties)
    };
    img_data = gici.data;
    width = gici.width;
    height = gici.height;
    channels = gici.data ? static_cast<uint64_t>(gici.data->channels.value) : 0;

}

vulkan::gpu_allocated_memory::gpu_allocated_memory(
    vulkan_state& vk_state,
    const vk::MemoryAllocateInfo& alloc_info
) :
    vk_state(&vk_state),
    device_memory(vk::raii::DeviceMemory(vk_state.device, alloc_info)),
    alloc_info(alloc_info)
{}

vulkan::gpu_allocated_memory::gpu_allocated_memory(vulkan::gpu_allocated_memory&& other) noexcept {
    *this = std::move(other);
};

vulkan::gpu_allocated_memory& vulkan::gpu_allocated_memory::operator=(gpu_allocated_memory&& other) noexcept {
    if (this == &other) return *this;
    device_memory = std::move(other.device_memory);
    alloc_info = other.alloc_info;
    buffers = std::move(other.buffers);
    images = std::move(other.images);
    vk_state = other.vk_state;
    offset = other.offset;
    map_data = other.map_data;
    other.map_data = nullptr;
    return *this;
}

bool vulkan::gpu_allocated_memory::can_fit(const vulkan::gpu_buffer& buffer) {
    vk::DeviceSize aligned_offset = odin5::math::align_up_to(offset, buffer.mem_reqs.alignment);
    return aligned_offset <= alloc_info.allocationSize and buffer.mem_reqs.size <= alloc_info.allocationSize - aligned_offset;
}

bool vulkan::gpu_allocated_memory::can_fit(const gpu_image& image) {
    vk::DeviceSize aligned_offset = odin5::math::align_up_to(offset, image.mem_reqs.alignment);
    return aligned_offset <= alloc_info.allocationSize and image.mem_reqs.size <= alloc_info.allocationSize - aligned_offset;
}

vulkan::buffer_key_t vulkan::gpu_allocated_memory::insert_buffer(gpu_buffer&& buffer) {
    #ifdef ODIN5_DEBUG
    if (buffer.alloc_info.memoryTypeIndex != this->alloc_info.memoryTypeIndex) {
        odin5::util::throw_except<std::runtime_error>("attempt to insert buffer into a memory block with different properties");
    }
    if (!can_fit(buffer)) {
        odin5::util::throw_except<std::runtime_error>("not enough size in memory");
    }
    #endif
    int32_t key = buffers.push_back(std::move(buffer));
    auto& buffer_r = buffers.c.back();

    offset = odin5::math::align_up_to(offset, buffer_r.mem_reqs.alignment);
    buffer_r->bindMemory(*device_memory, offset);
    buffer_r.memory_offset = offset;

    if (buffer_r.data) {
        write_into_buffer(key, buffer_r.data);
    }
    offset += buffer_r.mem_reqs.size;
    return key;
}

vulkan::gpu_buffer& vulkan::gpu_allocated_memory::query_buffer(vulkan::buffer_key_t key) {
    auto p = buffers.find(key.value);
    #ifdef ODIN5_DEBUG
    if (!p) {
        odin5::util::throw_except<std::runtime_error>("buffer doesnt exist");
    }
    #endif
    return *p;
}

vulkan::image_key_t vulkan::gpu_allocated_memory::insert_image(gpu_image&& image) {
    #ifdef ODIN5_DEBUG
    if (image.alloc_info.memoryTypeIndex != this->alloc_info.memoryTypeIndex) {
        odin5::util::throw_except<std::runtime_error>("attempt to insert image into a memory block with different properties");
    }
    if (!can_fit(image)) {
        odin5::util::throw_except<std::runtime_error>("not enough size in memory");
    }
    #endif
    int32_t key = images.push_back(std::move(image));
    auto& image_r = images.c.back();

    offset = odin5::math::align_up_to(offset, image_r.mem_reqs.alignment);
    image_r->bindMemory(*device_memory, offset);
    image_r.memory_offset = offset;
    offset += image_r.mem_reqs.size;
    return key;
}

vulkan::gpu_image& vulkan::gpu_allocated_memory::query_image(image_key_t key) {
    auto p = images.find(key.value);
    #ifdef ODIN5_DEBUG
    if (!p) {
        odin5::util::throw_except<std::runtime_error>("image doesnt exist");
    }
    #endif
    return *p;
}

void vulkan::gpu_allocated_memory::map() {
    if (map_data) return;
    map_data = device_memory.mapMemory(0, alloc_info.allocationSize);
}

void vulkan::gpu_allocated_memory::unmap() {
    if (!map_data) return;
    device_memory.unmapMemory();
    map_data = nullptr;
}

void vulkan::gpu_allocated_memory::write_into_buffer(vulkan::buffer_key_t key, const void* data) {
    auto& buffer = query_buffer(key);
    if (map_data) {
        memcpy(reinterpret_cast<std::byte*>(map_data) + buffer.memory_offset, data, buffer.buffer_info.size);
    }
    else {
        map();
        memcpy(reinterpret_cast<std::byte*>(map_data) + buffer.memory_offset, data, buffer.buffer_info.size);
        unmap();
    }
}

vulkan::gpu_allocated_memory::~gpu_allocated_memory() {
    unmap();
}

vulkan::gpu_uniform_buffer_memory::gpu_uniform_buffer_memory(vulkan_state_ref_t vk_state) {
    std::array<gpu_buffer, vulkan::FIF> buffers = odin5::util::construct_array_as<gpu_buffer, std::nullptr_t>(std::make_index_sequence<vulkan::FIF>());
    gpu_buffer_create_info uniform_buffer_create_info {
        .byte_size = sizeof(uniform_buffer_object),
        .usage = vk::BufferUsageFlagBits::eUniformBuffer,
        .properties = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
        .element_count = 1,
        .data = nullptr
    };
    for (size_t i = 0; i < vulkan::FIF; i++) {
        buffers[i] = {vk_state, uniform_buffer_create_info};
    }
    auto uniform_memory_alloc_info = buffers[0].alloc_info;
    uniform_memory_alloc_info.allocationSize = odin5::math::align_up_to(buffers[0].mem_reqs.size, buffers[0].mem_reqs.alignment) * vulkan::FIF;
    memory = {vk_state, uniform_memory_alloc_info};
    for (size_t i = 0; i < vulkan::FIF; i++) {
        keys[i] = memory.insert_buffer(std::move(buffers[i]));
    }
    memory.map();
}

vulkan::gpu_memory_manager::gpu_memory_manager(vulkan_state& vk_state) : vk_state(&vk_state) {
    gpu_buffer_create_info create_info{
        .byte_size = 128,
        .usage = vk::BufferUsageFlagBits::eTransferSrc,
        .properties = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
        .element_count = 1,
        .data = nullptr,
    };
    gpu_buffer buffer = {vk_state, create_info};
    auto staging_memory_alloc_info = buffer.alloc_info;
    staging_memory_alloc_info.allocationSize = DEFAULT_ALLOCATION_SIZE;
    staging_memory = {vk_state, staging_memory_alloc_info};
    staging_memory.wipe();
};

vulkan::buffer_memory_key_t vulkan::gpu_memory_manager::get_matching_memory(const gpu_buffer& buffer) {
    for (size_t i {0}; i < buffer_memory.map_size(); i++) {
        auto* memory_p = buffer_memory.find(static_cast<int32_t>(i));
        if (!memory_p) continue;
        if (memory_p->alloc_info.memoryTypeIndex == buffer.alloc_info.memoryTypeIndex and memory_p->can_fit(buffer)) {
            return static_cast<int32_t>(i);
        }
    }
    auto alloc_info = buffer.alloc_info;
    alloc_info.allocationSize = vulkan::DEFAULT_ALLOCATION_SIZE;
    #ifdef ODIN5_DEBUG
    if (alloc_info.allocationSize < buffer.alloc_info.allocationSize) {
        odin5::util::throw_except<std::runtime_error>("what the hell are you allocating?");
    }
    #endif
    int32_t key = buffer_memory.push_back({*vk_state, alloc_info});
    return key;
}

vulkan::image_memory_key_t vulkan::gpu_memory_manager::get_matching_memory(const gpu_image& image) {
    for (size_t i {0}; i < image_memory.map_size(); i++) {
        auto* memory_p = image_memory.find(static_cast<int32_t>(i));
        if (!memory_p) continue;
        if (memory_p->alloc_info.memoryTypeIndex == image.alloc_info.memoryTypeIndex and memory_p->can_fit(image)) {
            return static_cast<int32_t>(i);
        }
    }
    auto alloc_info = image.alloc_info;
    alloc_info.allocationSize = vulkan::DEFAULT_ALLOCATION_SIZE;
    #ifdef ODIN5_DEBUG
    if (alloc_info.allocationSize < image.alloc_info.allocationSize) {
        odin5::util::throw_except<std::runtime_error>("what the hell are you allocating?");
    }
    #endif
    int32_t key = image_memory.push_back({*vk_state, alloc_info});
    return key;
}

vulkan::gpu_allocated_memory& vulkan::gpu_memory_manager::query_memory(vulkan::buffer_memory_key_t key) {
    auto p = buffer_memory.find(key.value);
    #ifdef ODIN5_DEBUG
    if (!p) {
        odin5::util::throw_except<std::runtime_error>("memory doesnt exist");
    }
    #endif
    return *p;
}

vulkan::gpu_allocated_memory& vulkan::gpu_memory_manager::query_memory(vulkan::image_memory_key_t key) {
    auto p = image_memory.find(key.value);
    #ifdef ODIN5_DEBUG
    if (!p) {
        odin5::util::throw_except<std::runtime_error>("memory doesnt exist");
    }
    #endif
    return *p;
}

vulkan::gpu_buffer_accessor vulkan::gpu_memory_manager::insert_into_memory(vulkan::gpu_buffer&& buffer) {
    vulkan::buffer_memory_key_t memory_key = get_matching_memory(buffer);
    vulkan::buffer_key_t buffer_key = query_memory(memory_key).insert_buffer(std::move(buffer));
    return {memory_key, buffer_key};
}

vulkan::gpu_buffer_accessor vulkan::gpu_memory_manager::insert_into_memory_staged(gpu_buffer&& buffer) {
    auto size = buffer.buffer_info.size;
    gpu_buffer staging_buffer{
        *vk_state, gpu_buffer_create_info{
            .byte_size = buffer.buffer_info.size,
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .properties = vk::MemoryPropertyFlagBits::eHostVisible |
                          vk::MemoryPropertyFlagBits::eHostCoherent,
            .element_count = buffer.element_count,
            .data = buffer.data,
        }
    };
    vulkan::buffer_key_t staging_key = staging_memory.insert_buffer(std::move(staging_buffer));
    buffer.data = nullptr;
    vulkan::buffer_memory_key_t memory_key = get_matching_memory(buffer);
    vulkan::buffer_key_t buffer_key = query_memory(memory_key).insert_buffer(std::move(buffer));
    copy_buffer(*vk_state, staging_memory.query_buffer(staging_key), query_memory(memory_key).query_buffer(buffer_key), size);
    staging_memory.wipe();
    return {memory_key, buffer_key};
}

vulkan::gpu_image_accessor vulkan::gpu_memory_manager::insert_into_memory_staged(gpu_image&& image) {
    gpu_buffer staging_buffer{
        *vk_state, gpu_buffer_create_info{
            .byte_size = image.img_data->pixels.size() * sizeof(uint8_t),
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .properties = vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
            .element_count = static_cast<int32_t>(image.img_data->pixels.size()),
            .data = image.img_data->pixels.data()
        }
    };
    vulkan::buffer_key_t staging_key = staging_memory.insert_buffer(std::move(staging_buffer));
    image.img_data = nullptr;
    vulkan::image_memory_key_t memory_key = get_matching_memory(image);
    vulkan::image_key_t image_key = query_memory(memory_key).insert_image(std::move(image));

    auto& image_r = query_memory(memory_key).query_image(image_key);
    vk::raii::CommandBuffer command = begin_single_time_commands(*vk_state);
    transition_image_layout(command, image_r, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal);
    copy_buffer_to_image(command, staging_memory.query_buffer(staging_key), image_r);
    transition_image_layout(command, image_r, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal);
    end_single_time_commands(*vk_state, std::move(command));

    staging_memory.wipe();
    return {memory_key, image_key};
}

vulkan::gpu_buffer& vulkan::gpu_memory_manager::find_in_memory(vulkan::gpu_buffer_accessor key) {
    return query_memory(key.memory_key).query_buffer(key.buffer_key);
}

vulkan::gpu_image& vulkan::gpu_memory_manager::find_in_memory(vulkan::gpu_image_accessor key) {
    return query_memory(key.memory_key).query_image(key.image_key);
}

vulkan::gpu_resource_manager::gpu_resource_manager(vulkan_state& vk_state) : vk_state(&vk_state) {}

mesh_idx_t vulkan::gpu_resource_manager::create_mesh_buffers(const odin5::msh::mesh& mesh) {
    auto* vertex_p = mesh.vertices.data();
    size_t vertex_size = mesh.vertices.size();
    auto* index_p = mesh.indices.data();
    size_t index_size = mesh.indices.size();
    gpu_buffer_create_info create_info_vertex {
        .byte_size = vertex_size * sizeof(odin5::math::spatial::vertex),
        .usage = vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst,
        .properties = vk::MemoryPropertyFlagBits::eDeviceLocal,
        .element_count = static_cast<int32_t>(vertex_size),
        .data = vertex_p
    };
    gpu_buffer_accessor vertex_key = vk_state->memory_manager.insert_into_memory_staged({*vk_state, create_info_vertex});
    gpu_buffer_create_info create_info_index {
        .byte_size = index_size * sizeof(uint32_t),
        .usage = vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst,
        .properties = vk::MemoryPropertyFlagBits::eDeviceLocal,
        .element_count = static_cast<int32_t>(index_size),
        .data = index_p
    };
    gpu_buffer_accessor index_key = vk_state->memory_manager.insert_into_memory_staged({*vk_state, create_info_index});
    return meshes.push({vertex_key, index_key});
}

image_idx_t vulkan::gpu_resource_manager::create_image_resources(const odin5::img::image& image) {
    gpu_image_create_info create_info_image {
        .image_type = vk::ImageType::e2D,
        .format = vk::Format::eR8G8B8A8Srgb,
        .tiling = vk::ImageTiling::eOptimal,
        .usage = vk::ImageUsageFlagBits::eTransferDst |
                 vk::ImageUsageFlagBits::eSampled,
        .properties = vk::MemoryPropertyFlagBits::eDeviceLocal,
        .width = static_cast<uint32_t>(image.width),
        .height = static_cast<uint32_t>(image.height),
        .data = &image
    };
    gpu_image_accessor image_key = vk_state->memory_manager.insert_into_memory_staged({*vk_state, create_info_image});
    auto& image_buffer_r = vk_state->memory_manager.query_memory(image_key.memory_key).query_image(image_key.image_key);
    vk::ImageViewCreateInfo image_view_info{
        .image = image_buffer_r.vk_image,
        .viewType = vk::ImageViewType::e2D,
        .format = image_buffer_r.image_info.format,
        .subresourceRange = {.aspectMask = vk::ImageAspectFlagBits::eColor, .baseMipLevel = 0, .levelCount = 1, .baseArrayLayer = 0, .layerCount = 1}
    };

    auto image_view = vk::raii::ImageView(vk_state->device, image_view_info);

    vk::DescriptorImageInfo image_info{
        .sampler = *vk_state->sampler,
        .imageView = *image_view,
        .imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
    };

    uint32_t texture_index = current_descriptor_texture_index++;

    vk::WriteDescriptorSet write{
        .dstSet = *vk_state->texture_descriptor_set,
        .dstBinding = 0,
        .dstArrayElement = texture_index,
        .descriptorCount = 1,
        .descriptorType = vk::DescriptorType::eCombinedImageSampler,
        .pImageInfo = &image_info
    };

    vk_state->device.updateDescriptorSets(write, {});

    return images.push({image_key, std::move(image_view), texture_index});
}

vulkan::graphics_api_spec::graphics_api_spec(graphics_create_info gci, odin5::platform::window::active_window_api& window_api) {
    window_api_p = &window_api;
    create_instance(vulkan_, gci);
    create_debug_msgr(vulkan_); // runs fully only when in debug
    pick_physical_device(vulkan_);
    create_logical_device(vulkan_);
    create_descriptor_set_layouts(vulkan_);
    create_samplers(vulkan_);
}

surface_key_t vulkan::graphics_api_spec::create_surface(window::window_key_t wn) {
    auto key = vulkan_.surfaces.push(vulkan::surface{});
    auto& surface = vulkan_.surfaces[key];
    surface.wn_key = wn;
    create_surface_khr(vulkan_, *window_api_p, surface);
    if (first_window) {
        first_window = false;
        create_swap_chain_format(vulkan_, surface);
        create_graphics_pipeline(vulkan_);
        create_memory_managers(vulkan_);
        create_descriptor_pool(vulkan_);
        create_texture_descriptor_set(vulkan_);
        create_command_pool(vulkan_);
    }
    surface.uniform_buffer = gpu_uniform_buffer_memory{vulkan_};
    create_command_buffers(vulkan_, surface);
    create_swapchain(vulkan_, *window_api_p, surface);
    create_image_views(vulkan_, surface);
    create_frame_descriptor_sets(vulkan_, surface);
    create_synchronization_objects(vulkan_, surface);
    create_depth_resources(vulkan_, surface);
    return key;
}

void vulkan::graphics_api_spec::destroy_surface(surface_key_t sf) {
    vulkan_.device.waitIdle();
    vulkan_.surfaces.erase(sf);
}

void vulkan::graphics_api_spec::set_viewport(surface_key_t sf, glm::vec4 vp) {
    auto& surface = vulkan_.surfaces[sf];
    surface.dynamic_info.viewport = vp;
}

void vulkan::graphics_api_spec::set_scissor(surface_key_t sf, glm::vec4 sc) {
    auto& surface = vulkan_.surfaces[sf];
    surface.dynamic_info.scissor = sc;
}

void vulkan::graphics_api_spec::set_viewport_and_scissor(surface_key_t sf, glm::vec4 vp) {
    auto& surface = vulkan_.surfaces[sf];
    surface.dynamic_info.viewport = vp;
    surface.dynamic_info.scissor = vp;
}

void vulkan::graphics_api_spec::set_view_3d(surface_key_t sf, glm::mat4 view) {
    auto& surface = vulkan_.surfaces[sf];
    surface.dynamic_info.view_3d = view;
}

void vulkan::graphics_api_spec::set_proj_3d(surface_key_t sf, glm::mat4 proj) {
    auto& surface = vulkan_.surfaces[sf];
    surface.dynamic_info.proj_3d = proj;
}

void vulkan::graphics_api_spec::set_clear_color(surface_key_t sf, glm::vec4 clear) {
    auto& surface = vulkan_.surfaces[sf];
    surface.dynamic_info.clear_color = clear;
}

void vulkan::graphics_api_spec::draw(surface_key_t sf, draw_3d_submit_info_constref_t draw_info) {
    auto& surface = vulkan_.surfaces[sf];
    draw_frame(vulkan_, surface, draw_info);
}

void vulkan::graphics_api_spec::framebuffer_resized(surface_key_t sf) {
    auto& surface = vulkan_.surfaces[sf];
    recreate_swapchain(vulkan_, *window_api_p, surface);
}

mesh_idx_t vulkan::graphics_api_spec::upload_mesh(const odin5::msh::mesh& mesh) {
    return vulkan_.resource_manager.create_mesh_buffers(mesh);
}

image_idx_t vulkan::graphics_api_spec::upload_image(const odin5::img::image& image) {
    return vulkan_.resource_manager.create_image_resources(image);
}

vulkan::graphics_api_spec::~graphics_api_spec() {
    vulkan_.device.waitIdle();
}
