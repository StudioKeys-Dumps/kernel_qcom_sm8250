def register_modules(registry):
    registry.register(
        name = "drivers/platform/msm/qpnp-revid",
        out = "qpnp-revid.ko",
        config = "CONFIG_QPNP_REVID",
        srcs = [
            # do not sort
            "drivers/platform/msm/qpnp-revid.c",
        ],
    )
