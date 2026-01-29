/****************************************************************************
 * Minimal NMPC demo module
 ****************************************************************************/

#include <px4_platform_common/defines.h>
#include <px4_platform_common/module.h>
#include <px4_platform_common/module_params.h>
#include <px4_platform_common/px4_work_queue/ScheduledWorkItem.hpp>
#include <uORB/Subscription.hpp>
#include <uORB/topics/vehicle_local_position.h>

using namespace time_literals;

// Parameter access via param API; definition in nmpc_demo_params.c

class NmpcDemo : public ModuleBase<NmpcDemo>, public ModuleParams, public px4::ScheduledWorkItem {
public:
    NmpcDemo() : ModuleParams(nullptr), ScheduledWorkItem(MODULE_NAME, px4::wq_configurations::hp_default) {}
    ~NmpcDemo() override = default;

    static int task_spawn(int argc, char *argv[]);
    static int custom_command(int argc, char *argv[]);
    static int print_usage(const char *reason = nullptr);

    bool init() {
        ScheduleOnInterval(20_ms); // 50 Hz
        return true;
    }

private:
    void Run() override;

    // no params in minimal demo

    uORB::Subscription _veh_lpos_sub{ORB_ID(vehicle_local_position)};
};

void NmpcDemo::Run()
{
    if (should_exit()) {
        ScheduleClear();
        exit_and_cleanup();
        return;
    }

    // minimal demo: when running, print local position updates

    vehicle_local_position_s lpos{};
    if (_veh_lpos_sub.update(&lpos)) {
        // minimal demo: print current local position
        PX4_INFO("[nmpc_demo] x=%.2f y=%.2f z=%.2f", (double)lpos.x, (double)lpos.y, (double)lpos.z);
    }
}

int NmpcDemo::task_spawn(int argc, char *argv[])
{
    NmpcDemo *instance = new NmpcDemo();

    if (instance) {
        _object.store(instance);
        _task_id = task_id_is_work_queue;

        if (instance->init()) {
            return PX4_OK;
        }
    } else {
        PX4_ERR("alloc failed");
    }

    delete instance;
    _object.store(nullptr);
    _task_id = -1;
    return PX4_ERROR;
}

int NmpcDemo::custom_command(int argc, char *argv[])
{
    return print_usage("unknown command");
}

int NmpcDemo::print_usage(const char *reason)
{
    if (reason) {
        PX4_WARN("%s\n", reason);
    }

    PRINT_MODULE_DESCRIPTION(
        R"DESCR_STR(
Minimal NMPC demo module.
Enable with parameter NMPC_EN=1. Prints local position at 50 Hz.
)DESCR_STR");

    PRINT_MODULE_USAGE_NAME("nmpc_demo", "example");
    PRINT_MODULE_USAGE_COMMAND("start");
    PRINT_MODULE_USAGE_DEFAULT_COMMANDS();
    return 0;
}

extern "C" __EXPORT int nmpc_demo_main(int argc, char *argv[])
{
    return NmpcDemo::main(argc, argv);
}
