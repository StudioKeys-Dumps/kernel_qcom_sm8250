def register_modules(registry):
    registry.register(
        name = "drivers/bus/mhi/controllers/mhi_cntrl_qcom",
        out = "mhi_cntrl_qcom.ko",
        config = "CONFIG_MHI_QCOM",
        srcs = [
            # do not sort
            "drivers/bus/mhi/controllers/mhi_qcom.h",
            "drivers/bus/mhi/controllers/mhi_qcom.c",
            "drivers/bus/mhi/controllers/mhi_arch_qcom.c",
        ],
        deps = [
            # do not sort
            "drivers/bus/mhi/host/mhi",
            "drivers/esoc/qcom_esoc",
            "drivers/pci/controller/pci-msm-drv",
            "kernel/trace/qcom_ipc_logging",
        ],
    )
