load("//build/kernel/kleaf:kernel.bzl", "kernel_module_group")
load(":configs/kona_consolidate.bzl", "kona_consolidate_config")
load(":configs/kona_perf.bzl", "kona_perf_config")
load(":kleaf-scripts/android_build.bzl", "define_typical_android_build")
load(":kleaf-scripts/image_opts.bzl", "boot_image_opts")
load(":kleaf-scripts/vm_build.bzl", "define_typical_vm_build")
load(":target_variants.bzl", "la_variants")

target_name = "kona"

def define_kona():
    for variant in la_variants:
        board_kernel_cmdline_extras = []
        board_bootconfig_extras = []
        kernel_vendor_cmdline_extras = ["bootconfig"]

        if variant == "consolidate":
            board_bootconfig_extras += ["androidboot.serialconsole=1"]
            board_kernel_cmdline_extras += [
                # do not sort
                "console=ttyMSM0,115200n8",
                "qcom_geni_serial.con_enabled=1",
                "earlycon",
            ]
            kernel_vendor_cmdline_extras += [
                # do not sort
                "console=ttyMSM0,115200n8",
                "qcom_geni_serial.con_enabled=1",
                "earlycon",
            ]

            consolidate_build_img_opts = boot_image_opts(
                earlycon_addr = "qcom_geni,0x994000",
                kernel_vendor_cmdline_extras = kernel_vendor_cmdline_extras,
                board_kernel_cmdline_extras = board_kernel_cmdline_extras,
                board_bootconfig_extras = board_bootconfig_extras,
            )

        else:
            board_kernel_cmdline_extras += ["nosoftlockup console=ttynull qcom_geni_serial.con_enabled=0"]
            kernel_vendor_cmdline_extras += ["nosoftlockup console=ttynull qcom_geni_serial.con_enabled=0"]
            board_bootconfig_extras += ["androidboot.serialconsole=0"]

            perf_build_img_opts = boot_image_opts(
                earlycon_addr = "qcom_geni,0x994000",
                kernel_vendor_cmdline_extras = kernel_vendor_cmdline_extras,
                board_kernel_cmdline_extras = board_kernel_cmdline_extras,
                board_bootconfig_extras = board_bootconfig_extras,
            )

    define_typical_android_build(
        name = "kona",
        consolidate_config = kona_perf_config | kona_consolidate_config,
        perf_config = kona_perf_config,
        consolidate_build_img_opts = consolidate_build_img_opts,
        perf_build_img_opts = perf_build_img_opts,
        build_boot_images = False,
        include_techpack_modules = False,
        techpack_modules = [
            "audio-kernel-legacy:{}_modules",
            "camera-kernel-legacy:{}_modules",
            "bt-kernel:{}_btpower",
            "bt-kernel:{}_bt_fm_slim",
            "cvp-kernel-legacy:{}_modules",
            "datarmnet-ext/mem:{}_rmnet_mem",
            "datarmnet:{}_rmnet_ctl",
            "datarmnet:{}_rmnet_core",
            "display-drivers:{}_msm_drm",
            "dsp-kernel-legacy:{}_modules",
            "graphics-kernel:{}_msm_kgsl",
            "securemsm-kernel:{}_smcinvoke_dlkm",
            "securemsm-kernel:{}_tz_log_dlkm",
            "securemsm-kernel:{}_qseecom_dlkm",
            "securemsm-kernel:{}_hdcp_qseecom_dlkm",
            "securemsm-kernel:{}_qce50_dlkm",
            "securemsm-kernel:{}_qcedev-mod_dlkm",
            "securemsm-kernel:{}_qrng_dlkm",
            "securemsm-kernel:{}_qcrypto-msm_dlkm",
            "synx-kernel-legacy:{}_modules",
            "touch-drivers:{}_nt36532",
            "video-driver-legacy:{}_modules",
            "wlan/platform:{}_cnss2",
            "wlan/platform:{}_cnss_plat_ipc_qmi_svc",
            "wlan/platform:{}_cnss_nl",
            "wlan/platform:{}_cnss_prealloc",
            "wlan/platform:{}_cnss_utils",
            "wlan/platform:{}_wlan_firmware_service",
            "wlan/qcacld-3.0:{}_qca_cld_qca6390",
        ],
    )
