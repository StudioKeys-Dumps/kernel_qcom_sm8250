def register_modules(registry):
    registry.register(
        name = "drivers/esoc/qcom_esoc",
        out = "qcom_esoc.ko",
        config = "CONFIG_QCOM_ESOC",
        srcs = [
            # do not sort
            "drivers/esoc/esoc.h",
            "drivers/esoc/esoc-mdm.h",
            "drivers/esoc/esoc_ssr.h",
            "drivers/esoc/mdm-dbg.h",
            "drivers/esoc/esoc_ssr.c",
            "drivers/esoc/esoc_bus.c",
            "drivers/esoc/esoc_dev.c",
            "drivers/esoc/esoc_client.c",
            "drivers/esoc/esoc-mdm-pon.c",
            "drivers/esoc/esoc-mdm-4x.c",
            "drivers/esoc/esoc-mdm-drv.c",
        ],
        deps = [
            # do not sort
            "kernel/trace/qcom_ipc_logging",
        ],
    )
