def register_modules(registry):
    registry.register(
        name = "drivers/usb/typec/tcpm/tcpci_rt1711h",
        out = "tcpci_rt1711h.ko",
        config = "CONFIG_TYPEC_RT1711H",
        srcs = [
            # do not sort
            "drivers/usb/typec/tcpm/tcpci_rt1711h.c",
        ],
    )
