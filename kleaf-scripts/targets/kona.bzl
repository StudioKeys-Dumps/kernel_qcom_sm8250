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
            "nxp/opensource/driver:{}_nxp-nci",
            "qcom/opensource/audio-kernel-legacy:{}_modules",
            "qcom/opensource/camera-kernel-legacy:{}_modules",
            "qcom/opensource/bt-kernel:{}_btpower",
            "qcom/opensource/bt-kernel:{}_bt_fm_slim",
            "qcom/opensource/cvp-kernel-legacy:{}_modules",
            "qcom/opensource/dataipa:{}_gsim",
            "qcom/opensource/dataipa:{}_ipam",
            "qcom/opensource/dataipa:{}_ipanetm",
            "qcom/opensource/datarmnet-ext/mem:{}_rmnet_mem",
            "qcom/opensource/datarmnet:{}_rmnet_ctl",
            "qcom/opensource/datarmnet:{}_rmnet_core",
            "qcom/opensource/display-drivers:{}_msm_drm",
            "qcom/opensource/dsp-kernel-legacy:{}_modules",
            "qcom/opensource/graphics-kernel:{}_msm_kgsl",
            "qcom/opensource/mm-drivers/msm_ext_display:{}_msm_ext_display",
            "qcom/opensource/securemsm-kernel:{}_smcinvoke_dlkm",
            "qcom/opensource/securemsm-kernel:{}_tz_log_dlkm",
            "qcom/opensource/securemsm-kernel:{}_qseecom_dlkm",
            "qcom/opensource/securemsm-kernel:{}_hdcp_qseecom_dlkm",
            "qcom/opensource/securemsm-kernel:{}_qce50_dlkm",
            "qcom/opensource/securemsm-kernel:{}_qcedev-mod_dlkm",
            "qcom/opensource/securemsm-kernel:{}_qrng_dlkm",
            "qcom/opensource/securemsm-kernel:{}_qcrypto-msm_dlkm",
            "qcom/opensource/synx-kernel-legacy:{}_modules",
            "qcom/opensource/touch-drivers:{}_xiaomi_touch",
            "qcom/opensource/touch-drivers:{}_nt36532",
            "qcom/opensource/video-driver-legacy:{}_modules",
            "qcom/opensource/wlan/platform:{}_cnss2",
            "qcom/opensource/wlan/platform:{}_cnss_plat_ipc_qmi_svc",
            "qcom/opensource/wlan/platform:{}_cnss_nl",
            "qcom/opensource/wlan/platform:{}_cnss_prealloc",
            "qcom/opensource/wlan/platform:{}_cnss_utils",
            "qcom/opensource/wlan/platform:{}_wlan_firmware_service",
            "qcom/opensource/wlan/qcacld-3.0:{}_qca_cld_qca6390",
        ],
    )
