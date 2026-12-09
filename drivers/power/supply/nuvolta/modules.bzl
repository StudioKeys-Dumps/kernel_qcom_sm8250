def register_modules(registry):
    registry.register(
        name = "drivers/power/supply/nuvolta/nu1665",
        out = "nu1665.ko",
        config = "CONFIG_FUDA_1665",
        srcs = [
            # do not sort
            "drivers/power/supply/nuvolta/nu1665_fw.h",
            "drivers/power/supply/nuvolta/nu1665.h",
            "drivers/power/supply/nuvolta/nu1665.c",
        ],
        deps = [
            # do not sort
            "drivers/power/supply/qcom/pmic-voter",
        ],
    )
