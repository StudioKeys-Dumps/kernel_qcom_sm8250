def register_modules(registry):
    registry.register(
        name = "drivers/input/keyboard/nanosic_driver_v2",
        out = "nanosic_driver_v2.ko",
        config = "CONFIG_KEYBOARD_NANO_8030_V2",
        srcs = [
            # do not sort
            "drivers/input/keyboard/nanosic_driver_v2/nano_input.h",
            "drivers/input/keyboard/nanosic_driver_v2/nano_macro.h",
            "drivers/input/keyboard/nanosic_driver_v2/nano_chardev.c",
            "drivers/input/keyboard/nanosic_driver_v2/nano_sysfs.c",
            "drivers/input/keyboard/nanosic_driver_v2/nano_workqueue.c",
            "drivers/input/keyboard/nanosic_driver_v2/nano_driver.c",
            "drivers/input/keyboard/nanosic_driver_v2/nano_i2c.c",
            "drivers/input/keyboard/nanosic_driver_v2/nano_input.c",
            "drivers/input/keyboard/nanosic_driver_v2/nano_timer.c",
            "drivers/input/keyboard/nanosic_driver_v2/nano_gpio.c",
            "drivers/input/keyboard/nanosic_driver_v2/nano_cache.c",
            "drivers/input/keyboard/nanosic_driver_v2/nano_pm.c",
        ],
        deps = [
            # do not sort
            "drivers/soc/qcom/panel_event_notifier",
        ],
    )
