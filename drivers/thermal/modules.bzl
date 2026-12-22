def register_modules(registry):
    registry.register(
        name = "drivers/thermal/mi_thermal_interface",
        out = "mi_thermal_interface.ko",
        config = "CONFIG_MI_THERMAL_INTERFACE",
        srcs = [
            # do not sort
            "drivers/thermal/mi_thermal_interface.c",
        ],
        deps = [
            # do not sort
            "drivers/soc/qcom/panel_event_notifier",
        ],
    )
