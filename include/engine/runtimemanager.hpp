#pragma once

#include "core/enum.hpp"
#include "core/event.hpp"
#include "core/utilities.hpp"
#include "platform/window/windowapi.hpp"

namespace odin5{
namespace engine{

    class runtime_manager {
        private:
            using loop_predicate_t = std::function<bool()>;
            loop_predicate_t loop_predicate_ = []{ return false; };
            bool terminated_ = false;
            odin5::platform::window::active_window_api& wn_api;
            double last_unix = odin5::util::unix_time<double>();
            double delta_time = 0.005;
            odin5::enm::error_t loop_detail_();

        public:
            runtime_manager(odin5::platform::window::active_window_api& wn_api);
            ~runtime_manager() = default;
            odin5::enm::error_t update();
            void set_loop_predicate(loop_predicate_t fun);
            odin5::enm::error_t loop();
            odin5::enm::error_t loop(loop_predicate_t fun);
            void terminate();

            odin5::event::basic_event<double> logic_step;
            odin5::event::basic_event<> render_step;

    };
}
}
