# Add unprotected modules corresponding to each platform
_unprotected_modules_map = {
    "sun_consolidate": [
        # keep sorted
    ],
    "sun_perf": [
        # keep sorted
    ],
    "canoe_consolidate": [
        # keep sorted
    ],
    "canoe_perf": [
        # keep sorted
    ],
    "kona_consolidate": [
        # keep sorted
    ],
    "kona_perf": [
        # keep sorted
    ],
    "lahaina_consolidate": [
        # keep sorted
    ],
    "lahaina_perf": [
        # keep sorted
    ],
    "bengal_consolidate": [
        # keep sorted
    ],
    "bengal_perf": [
        # keep sorted
    ],
    "monaco_consolidate": [
        # keep sorted
    ],
    "monaco_perf": [
        # keep sorted
    ],
    "malabar_consolidate": [
        # keep sorted
    ],
    "malabar_perf": [
        # keep sorted
    ],
    "seraph_consolidate": [
        # keep sorted
    ],
    "seraph_perf": [
        # keep sorted
    ],
    "waipio_consolidate": [
        # keep sorted
    ],
    "waipio_perf": [
        # keep sorted
    ],
}

def get_unprotected_vendor_modules_list(msm_target = None):
    """ Provides the list of unprotected vendor modules.

    Args:
      msm_target: name of target_variant platform (e.g. "sun_perf").

    Returns:
      The list of unprotected vendor modules for the given msm_target.
    """
    unprotected_modules_list = []
    for t, m in _unprotected_modules_map.items():
        if msm_target in t:
            unprotected_modules_list = [] + _unprotected_modules_map[msm_target]
    return unprotected_modules_list
