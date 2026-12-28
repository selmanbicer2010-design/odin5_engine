#include "engine/runtimemanager.hpp"
#include "core/enum.hpp"

odin5::engine::runtime_manager::runtime_manager(odin5::platform::window::active_window_api& wn_api) : wn_api(wn_api) {

}

odin5::enm::error_t odin5::engine::runtime_manager::update() {
    wn_api.update();
    double now = odin5::util::unix_time<double>();
    delta_time = now - last_unix;
    last_unix = now;
    logic_step.fire(delta_time);
    render_step.fire();
    return odin5::enm::err::NONE;
}

odin5::enm::error_t odin5::engine::runtime_manager::loop_detail_() {
    while (!terminated_) {
        update();
        if (!loop_predicate_()) terminated_ = true;
    }
    return odin5::enm::err::NONE;
}

void odin5::engine::runtime_manager::set_loop_predicate(loop_predicate_t fun) {
    loop_predicate_ = fun;
}

odin5::enm::error_t odin5::engine::runtime_manager::loop() {
    return loop_detail_();
}

odin5::enm::error_t odin5::engine::runtime_manager::loop(loop_predicate_t fun) {
    set_loop_predicate(fun);
    return loop_detail_();
}

void odin5::engine::runtime_manager::terminate() {
    terminated_ = true;
}
