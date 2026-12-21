/*
 * SPDX-FileCopyrightText: 2024 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "libwifi-hal-wrapper"

#include <dirent.h>
#include <dlfcn.h>
#include <net/if.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <log/log.h>

#include "wifi_hal_legacy.h"

#define WIFI_HAL_LIB_NAME "libwifi-hal-mtk.so"
#define WIFI_HAL_INIT_FUNC_NAME "init_wifi_vendor_hal_func_table"

#define SET_IF_NOT_NULL(fn_ptr, fln_ptr, member)  \
    do {                                          \
        if ((fln_ptr) && (fln_ptr)->member) {     \
            (fn_ptr)->member = (fln_ptr)->member; \
        }                                         \
    } while (0)

#define WRAP_IF_NOT_NULL(fn_ptr, fln_ptr, member)  \
    do {                                           \
        if ((fln_ptr) && (fln_ptr)->member) {      \
            (fn_ptr)->member = wrapper_##member;   \
        }                                          \
    } while (0)

// Matches libwifi-hal-mtk.so's internal wifi_interface_info layout (24 bytes on LP64).
struct MtkWifiInterfaceInfo {
    wifi_handle handle;
    char name[9];
    char pad[3];
    int id;
};
static_assert(sizeof(MtkWifiInterfaceInfo) == sizeof(wifi_handle) + 16,
              "Unexpected MtkWifiInterfaceInfo size");

static wifi_hal_legacy_fn* fln = nullptr;
static void* lib_handle = nullptr;

static std::mutex g_iface_mutex;
static std::unordered_set<std::string> g_virtual_ifaces;
static std::unordered_map<std::string, std::unique_ptr<MtkWifiInterfaceInfo>> g_synth_ifaces;
static std::vector<wifi_interface_handle> g_merged_ifaces;

static bool is_wifi_iface_name(const char* name) {
    return name && (!strncmp(name, "wlan", 4) || !strncmp(name, "p2p", 3) || !strncmp(name, "ap", 2));
}

static wifi_error wrapper_wifi_initialize(wifi_handle* handle) {
    wifi_error ret = fln->wifi_initialize(handle);
    std::lock_guard<std::mutex> lock(g_iface_mutex);
    g_virtual_ifaces.clear();
    g_merged_ifaces.clear();
    g_synth_ifaces.clear();
    return ret;
}

static void wrapper_wifi_cleanup(wifi_handle handle, wifi_cleaned_up_handler handler) {
    fln->wifi_cleanup(handle, handler);
    std::lock_guard<std::mutex> lock(g_iface_mutex);
    g_virtual_ifaces.clear();
    g_merged_ifaces.clear();
    g_synth_ifaces.clear();
}

static wifi_error wrapper_wifi_virtual_interface_create(wifi_handle handle, const char* ifname,
                                                        wifi_interface_type iface_type) {
    wifi_error ret = fln->wifi_virtual_interface_create(handle, ifname, iface_type);
    if (ret == WIFI_ERROR_NONE && ifname && *ifname) {
        std::lock_guard<std::mutex> lock(g_iface_mutex);
        g_virtual_ifaces.insert(ifname);
    }
    return ret;
}

#ifndef USE_PRE_U_QPR2_STRUCT
static wifi_error wrapper_wifi_virtual_interface_create_with_vendor_data(
        wifi_handle handle, const char* ifname, wifi_interface_type iface_type,
        wifi_vendor_data* vendor_data) {
    wifi_error ret =
            fln->wifi_virtual_interface_create_with_vendor_data(handle, ifname, iface_type,
                                                               vendor_data);
    if (ret == WIFI_ERROR_NONE && ifname && *ifname) {
        std::lock_guard<std::mutex> lock(g_iface_mutex);
        g_virtual_ifaces.insert(ifname);
    }
    return ret;
}
#endif

static wifi_error wrapper_wifi_virtual_interface_delete(wifi_handle handle, const char* ifname) {
    if (ifname && *ifname) {
        std::lock_guard<std::mutex> lock(g_iface_mutex);
        g_virtual_ifaces.erase(ifname);
    }
    return fln->wifi_virtual_interface_delete(handle, ifname);
}

static wifi_error wrapper_wifi_get_ifaces(wifi_handle handle, int* num,
                                          wifi_interface_handle** interfaces) {
    if (!handle || !num || !interfaces) {
        return WIFI_ERROR_INVALID_ARGS;
    }

    int base_num = 0;
    wifi_interface_handle* base_ifaces = nullptr;
    wifi_error ret = fln->wifi_get_ifaces(handle, &base_num, &base_ifaces);
    if (ret != WIFI_ERROR_NONE) {
        return ret;
    }

    std::lock_guard<std::mutex> lock(g_iface_mutex);
    g_merged_ifaces.clear();
    std::unordered_set<std::string> seen_names;

    if (base_ifaces && base_num > 0) {
        for (int i = 0; i < base_num; ++i) {
            if (!base_ifaces[i]) continue;
            g_merged_ifaces.push_back(base_ifaces[i]);
            char buf[32] = {0};
            if (fln->wifi_get_iface_name &&
                fln->wifi_get_iface_name(base_ifaces[i], buf, sizeof(buf) - 1) == WIFI_ERROR_NONE &&
                buf[0] != '\0') {
                seen_names.insert(buf);
            }
        }
    }

    DIR* dir = opendir("/sys/class/net");
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            const char* name = entry->d_name;
            if (name[0] == '.') continue;
            if (!is_wifi_iface_name(name) && g_virtual_ifaces.count(name) == 0) continue;
            if (seen_names.count(name) != 0) continue;

            unsigned int ifidx = if_nametoindex(name);
            if (ifidx == 0) continue;

            auto& synth = g_synth_ifaces[name];
            if (!synth) {
                synth = std::make_unique<MtkWifiInterfaceInfo>();
            }
            synth->handle = handle;
            memset(synth->name, 0, sizeof(synth->name));
            snprintf(synth->name, sizeof(synth->name), "%s", name);
            synth->id = static_cast<int>(ifidx);

            g_merged_ifaces.push_back(reinterpret_cast<wifi_interface_handle>(synth.get()));
            seen_names.insert(name);
            ALOGI("Synthesized dynamic interface handle for %s (ifindex=%u)", name, ifidx);
        }
        closedir(dir);
    }

    *num = static_cast<int>(g_merged_ifaces.size());
    *interfaces = g_merged_ifaces.data();
    return WIFI_ERROR_NONE;
}

static wifi_error wrapper_wifi_get_iface_name(wifi_interface_handle iface, char* name, size_t size) {
    if (!iface || !name || size == 0) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_get_iface_name(iface, name, size);
}

static wifi_error wrapper_wifi_get_supported_feature_set(wifi_interface_handle iface,
                                                         feature_set* set) {
    if (!iface || !set) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_get_supported_feature_set(iface, set);
}

static wifi_error wrapper_wifi_set_scanning_mac_oui(wifi_interface_handle iface,
                                                    unsigned char* oui) {
    if (!iface || !oui) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_set_scanning_mac_oui(iface, oui);
}

static wifi_error wrapper_wifi_get_valid_channels(wifi_interface_handle iface, int band,
                                                  int max_channels, wifi_channel* channels,
                                                  int* num_channels) {
    if (!iface || !channels || !num_channels) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_get_valid_channels(iface, band, max_channels, channels, num_channels);
}

static wifi_error wrapper_wifi_set_nodfs_flag(wifi_interface_handle iface, u32 nodfs) {
    if (!iface) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_set_nodfs_flag(iface, nodfs);
}

static wifi_error wrapper_wifi_set_country_code(wifi_interface_handle iface,
                                                const char* country_code) {
    if (!iface || !country_code) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_set_country_code(iface, country_code);
}

static wifi_error wrapper_wifi_get_firmware_version(wifi_interface_handle iface, char* buffer,
                                                    int buffer_size) {
    if (!iface || !buffer || buffer_size <= 0) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_get_firmware_version(iface, buffer, buffer_size);
}

static wifi_error wrapper_wifi_get_driver_version(wifi_interface_handle iface, char* buffer,
                                                  int buffer_size) {
    if (!iface || !buffer || buffer_size <= 0) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_get_driver_version(iface, buffer, buffer_size);
}

static wifi_error wrapper_wifi_set_link_stats(wifi_interface_handle iface,
                                              wifi_link_layer_params params) {
    if (!iface) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_set_link_stats(iface, params);
}

static wifi_error wrapper_wifi_get_link_stats(wifi_request_id id, wifi_interface_handle iface,
                                              wifi_stats_result_handler handler) {
    if (!iface) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_get_link_stats(id, iface, handler);
}

static wifi_error wrapper_wifi_clear_link_stats(wifi_interface_handle iface, u32 stats_clear_req_mask,
                                                u32* stats_clear_rsp_mask, u8 stop_req,
                                                u8* stop_rsp) {
    if (!iface) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_clear_link_stats(iface, stats_clear_req_mask, stats_clear_rsp_mask, stop_req,
                                      stop_rsp);
}

static wifi_error wrapper_wifi_get_roaming_capabilities(wifi_interface_handle iface,
                                                        wifi_roaming_capabilities* caps) {
    if (!iface || !caps) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_get_roaming_capabilities(iface, caps);
}

static wifi_error wrapper_wifi_enable_firmware_roaming(wifi_interface_handle iface,
                                                       fw_roaming_state_t state) {
    if (!iface) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_enable_firmware_roaming(iface, state);
}

static wifi_error wrapper_wifi_configure_roaming(wifi_interface_handle iface,
                                                 wifi_roaming_config* roaming_config) {
    if (!iface || !roaming_config) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_configure_roaming(iface, roaming_config);
}

static wifi_error wrapper_wifi_select_tx_power_scenario(wifi_interface_handle iface,
                                                        wifi_power_scenario scenario) {
    if (!iface) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_select_tx_power_scenario(iface, scenario);
}

static wifi_error wrapper_wifi_get_driver_memory_dump(wifi_interface_handle iface,
                                                      wifi_driver_memory_dump_callbacks callbacks) {
    if (!iface) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_get_driver_memory_dump(iface, callbacks);
}

static wifi_error wrapper_wifi_get_firmware_memory_dump(wifi_interface_handle iface,
                                                        wifi_firmware_memory_dump_handler handler) {
    if (!iface) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_get_firmware_memory_dump(iface, handler);
}

static wifi_error wrapper_wifi_set_latency_mode(wifi_interface_handle iface,
                                                wifi_latency_mode mode) {
    if (!iface) return WIFI_ERROR_INVALID_ARGS;
    return fln->wifi_set_latency_mode(iface, mode);
}

wifi_error init_wifi_vendor_hal_func_table(wifi_hal_fn* fn) {
    init_wifi_vendor_hal_func_table_legacy_t init_fn;
    wifi_error ret = WIFI_ERROR_NONE;

    fln = (wifi_hal_legacy_fn*)calloc(1, sizeof(wifi_hal_legacy_fn));
    if (!fln) {
        ret = WIFI_ERROR_OUT_OF_MEMORY;
        goto out;
    }

    lib_handle = dlopen(WIFI_HAL_LIB_NAME, RTLD_LAZY);
    if (!lib_handle) {
        ALOGE("Failed to open vendor library %s.", WIFI_HAL_LIB_NAME);
        ret = WIFI_ERROR_UNKNOWN;
        goto error;
    }

    init_fn = (init_wifi_vendor_hal_func_table_legacy_t)dlsym(lib_handle, WIFI_HAL_INIT_FUNC_NAME);
    if (!init_fn) {
        ALOGE("Failed to locate vendor HAL init function.");
        ret = WIFI_ERROR_UNKNOWN;
        goto error;
    }

    ret = init_fn(fln);
    if (ret != WIFI_ERROR_NONE) {
        ALOGE("Vendor HAL init function returns %d.", ret);
        goto error;
    }

    WRAP_IF_NOT_NULL(fn, fln, wifi_initialize);
    SET_IF_NOT_NULL(fn, fln, wifi_wait_for_driver_ready);
    WRAP_IF_NOT_NULL(fn, fln, wifi_cleanup);
    SET_IF_NOT_NULL(fn, fln, wifi_event_loop);
    SET_IF_NOT_NULL(fn, fln, wifi_get_error_info);
    WRAP_IF_NOT_NULL(fn, fln, wifi_get_supported_feature_set);
    SET_IF_NOT_NULL(fn, fln, wifi_get_concurrency_matrix);
    WRAP_IF_NOT_NULL(fn, fln, wifi_set_scanning_mac_oui);
    SET_IF_NOT_NULL(fn, fln, wifi_get_supported_channels);
    SET_IF_NOT_NULL(fn, fln, wifi_is_epr_supported);
    WRAP_IF_NOT_NULL(fn, fln, wifi_get_ifaces);
    WRAP_IF_NOT_NULL(fn, fln, wifi_get_iface_name);
    SET_IF_NOT_NULL(fn, fln, wifi_set_iface_event_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_reset_iface_event_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_start_gscan);
    SET_IF_NOT_NULL(fn, fln, wifi_stop_gscan);
    SET_IF_NOT_NULL(fn, fln, wifi_get_cached_gscan_results);
    SET_IF_NOT_NULL(fn, fln, wifi_set_bssid_hotlist);
    SET_IF_NOT_NULL(fn, fln, wifi_reset_bssid_hotlist);
    SET_IF_NOT_NULL(fn, fln, wifi_set_significant_change_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_reset_significant_change_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_get_gscan_capabilities);
    WRAP_IF_NOT_NULL(fn, fln, wifi_set_link_stats);
    WRAP_IF_NOT_NULL(fn, fln, wifi_get_link_stats);
    WRAP_IF_NOT_NULL(fn, fln, wifi_clear_link_stats);
    WRAP_IF_NOT_NULL(fn, fln, wifi_get_valid_channels);
    SET_IF_NOT_NULL(fn, fln, wifi_rtt_range_request);
#ifndef USE_PRE_U_QPR2_STRUCT
    SET_IF_NOT_NULL(fn, fln, wifi_rtt_range_request_v3);
#ifndef USE_PRE_BAKLAVA_QPR0_STRUCT
    SET_IF_NOT_NULL(fn, fln, wifi_rtt_range_request_v4);
#endif
#endif
    SET_IF_NOT_NULL(fn, fln, wifi_rtt_range_cancel);
    SET_IF_NOT_NULL(fn, fln, wifi_get_rtt_capabilities);
#ifndef USE_PRE_U_QPR2_STRUCT
    SET_IF_NOT_NULL(fn, fln, wifi_get_rtt_capabilities_v3);
#ifndef USE_PRE_BAKLAVA_QPR0_STRUCT
    SET_IF_NOT_NULL(fn, fln, wifi_get_rtt_capabilities_v4);
#endif
#endif
    SET_IF_NOT_NULL(fn, fln, wifi_rtt_get_responder_info);
    SET_IF_NOT_NULL(fn, fln, wifi_enable_responder);
    SET_IF_NOT_NULL(fn, fln, wifi_disable_responder);
    WRAP_IF_NOT_NULL(fn, fln, wifi_set_nodfs_flag);
    SET_IF_NOT_NULL(fn, fln, wifi_start_logging);
    SET_IF_NOT_NULL(fn, fln, wifi_set_epno_list);
    SET_IF_NOT_NULL(fn, fln, wifi_reset_epno_list);
    WRAP_IF_NOT_NULL(fn, fln, wifi_set_country_code);
    WRAP_IF_NOT_NULL(fn, fln, wifi_get_firmware_memory_dump);
    SET_IF_NOT_NULL(fn, fln, wifi_set_log_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_reset_log_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_set_alert_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_reset_alert_handler);
    WRAP_IF_NOT_NULL(fn, fln, wifi_get_firmware_version);
    SET_IF_NOT_NULL(fn, fln, wifi_get_ring_buffers_status);
    SET_IF_NOT_NULL(fn, fln, wifi_get_logger_supported_feature_set);
    SET_IF_NOT_NULL(fn, fln, wifi_get_ring_data);
    SET_IF_NOT_NULL(fn, fln, wifi_enable_tdls);
    SET_IF_NOT_NULL(fn, fln, wifi_disable_tdls);
    SET_IF_NOT_NULL(fn, fln, wifi_get_tdls_status);
    SET_IF_NOT_NULL(fn, fln, wifi_get_tdls_capabilities);
    WRAP_IF_NOT_NULL(fn, fln, wifi_get_driver_version);
    SET_IF_NOT_NULL(fn, fln, wifi_set_passpoint_list);
    SET_IF_NOT_NULL(fn, fln, wifi_reset_passpoint_list);
    SET_IF_NOT_NULL(fn, fln, wifi_set_lci);
    SET_IF_NOT_NULL(fn, fln, wifi_set_lcr);
    SET_IF_NOT_NULL(fn, fln, wifi_start_sending_offloaded_packet);
    SET_IF_NOT_NULL(fn, fln, wifi_stop_sending_offloaded_packet);
    SET_IF_NOT_NULL(fn, fln, wifi_start_rssi_monitoring);
    SET_IF_NOT_NULL(fn, fln, wifi_stop_rssi_monitoring);
    SET_IF_NOT_NULL(fn, fln, wifi_get_wake_reason_stats);
    SET_IF_NOT_NULL(fn, fln, wifi_configure_nd_offload);
    WRAP_IF_NOT_NULL(fn, fln, wifi_get_driver_memory_dump);
    SET_IF_NOT_NULL(fn, fln, wifi_start_pkt_fate_monitoring);
    SET_IF_NOT_NULL(fn, fln, wifi_get_tx_pkt_fates);
    SET_IF_NOT_NULL(fn, fln, wifi_get_rx_pkt_fates);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_enable_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_disable_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_publish_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_publish_cancel_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_subscribe_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_subscribe_cancel_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_transmit_followup_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_stats_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_config_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_tca_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_beacon_sdf_payload_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_register_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_get_version);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_get_capabilities);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_data_interface_create);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_data_interface_delete);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_data_request_initiator);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_data_indication_response);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_data_end);
    SET_IF_NOT_NULL(fn, fln, wifi_get_packet_filter_capabilities);
    SET_IF_NOT_NULL(fn, fln, wifi_set_packet_filter);
    SET_IF_NOT_NULL(fn, fln, wifi_read_packet_filter);
    WRAP_IF_NOT_NULL(fn, fln, wifi_get_roaming_capabilities);
    WRAP_IF_NOT_NULL(fn, fln, wifi_enable_firmware_roaming);
    WRAP_IF_NOT_NULL(fn, fln, wifi_configure_roaming);
    WRAP_IF_NOT_NULL(fn, fln, wifi_select_tx_power_scenario);
    SET_IF_NOT_NULL(fn, fln, wifi_reset_tx_power_scenario);
    SET_IF_NOT_NULL(fn, fln, wifi_set_radio_mode_change_handler);
    WRAP_IF_NOT_NULL(fn, fln, wifi_set_latency_mode);
    SET_IF_NOT_NULL(fn, fln, wifi_set_thermal_mitigation_mode);
    WRAP_IF_NOT_NULL(fn, fln, wifi_virtual_interface_create);
    WRAP_IF_NOT_NULL(fn, fln, wifi_virtual_interface_delete);
    SET_IF_NOT_NULL(fn, fln, wifi_map_dscp_access_category);
    SET_IF_NOT_NULL(fn, fln, wifi_reset_dscp_mapping);
    SET_IF_NOT_NULL(fn, fln, wifi_set_subsystem_restart_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_get_supported_iface_name);
    SET_IF_NOT_NULL(fn, fln, wifi_early_initialize);
    SET_IF_NOT_NULL(fn, fln, wifi_get_chip_feature_set);
    SET_IF_NOT_NULL(fn, fln, wifi_multi_sta_set_primary_connection);
    SET_IF_NOT_NULL(fn, fln, wifi_multi_sta_set_use_case);
    SET_IF_NOT_NULL(fn, fln, wifi_set_coex_unsafe_channels);
    SET_IF_NOT_NULL(fn, fln, wifi_set_voip_mode);
#ifndef USE_PRE_U_QPR2_STRUCT
    SET_IF_NOT_NULL(fn, fln, wifi_twt_get_capabilities);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_register_events);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_session_setup);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_session_update);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_session_suspend);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_session_resume);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_session_teardown);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_session_get_stats);
#endif
    SET_IF_NOT_NULL(fn, fln, wifi_twt_register_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_get_capability);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_setup_request);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_teardown_request);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_info_frame_request);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_get_stats);
    SET_IF_NOT_NULL(fn, fln, wifi_twt_clear_stats);
    SET_IF_NOT_NULL(fn, fln, wifi_set_dtim_config);
    SET_IF_NOT_NULL(fn, fln, wifi_get_usable_channels);
    SET_IF_NOT_NULL(fn, fln, wifi_trigger_subsystem_restart);
    SET_IF_NOT_NULL(fn, fln, wifi_set_indoor_state);
    SET_IF_NOT_NULL(fn, fln, wifi_get_supported_radio_combinations_matrix);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_rtt_chre_enable_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_rtt_chre_disable_request);
    SET_IF_NOT_NULL(fn, fln, wifi_chre_register_handler);
    SET_IF_NOT_NULL(fn, fln, wifi_enable_tx_power_limits);
    SET_IF_NOT_NULL(fn, fln, wifi_get_cached_scan_results);
    SET_IF_NOT_NULL(fn, fln, wifi_get_chip_capabilities);
    SET_IF_NOT_NULL(fn, fln, wifi_get_supported_iface_concurrency_matrix);
    SET_IF_NOT_NULL(fn, fln, wifi_enable_sta_channel_for_peer_network);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_suspend_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_resume_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_pairing_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_pairing_indication_response);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_bootstrapping_request);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_bootstrapping_indication_response);
    SET_IF_NOT_NULL(fn, fln, wifi_set_scan_mode);
    SET_IF_NOT_NULL(fn, fln, wifi_nan_pairing_end);
    SET_IF_NOT_NULL(fn, fln, wifi_set_mlo_mode);
#ifndef USE_PRE_U_QPR2_STRUCT
    WRAP_IF_NOT_NULL(fn, fln, wifi_virtual_interface_create_with_vendor_data);
#endif

out:
    return ret;
error:
    free(fln);
    if (lib_handle) dlclose(lib_handle);
    return ret;
}
