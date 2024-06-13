/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2024 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysinfo.h>

#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "cellular_priv.h"
#include "cellular_utils.h"
#include "cellular_soc_utils.h"

#define ME "utils"

/**
 * @brief callback function for when the NetDev status changes
 */
static void _netdev_link_state_cb(UNUSED const char* const sig_name,
                                  const amxc_var_t* const data,
                                  void* const priv) {
    cell_iface_t* cell_iface = NULL;
    const char* new_state = NULL;
    const char* old_state = NULL;

    when_null_trace(priv, exit, ERROR, "private data should contain data");
    cell_iface = (cell_iface_t*) priv;

    old_state = GETP_CHAR(data, "parameters.State.from");
    new_state = GETP_CHAR(data, "parameters.State.to");

    SAH_TRACEZ_INFO(ME, "%s State changed from %s to %s", cell_iface->object->name, old_state, new_state);
    dm_cell_iface_update_status(cell_iface, new_state);

exit:
    return;
}

/**
 * @brief Sets the Status parameter for the cell_iface->object to the current State value in NetDev
 * @param cell_iface pointer to cell_iface_t structure
 * @param ctx pointer to the bus context that provides NetDev.Link.
 */
static void netdev_link_get_initial_state(cell_iface_t* cell_iface, amxb_bus_ctx_t* ctx) {
    int rv = AMXB_ERROR_UNKNOWN;
    amxc_var_t data;
    const char* new_state = NULL;
    amxc_string_t rel_path;

    amxc_string_init(&rel_path, 0);
    amxc_var_init(&data);

    when_null(cell_iface, exit);

    if(ctx != NULL) {
        amxc_string_setf(&rel_path, "NetDev.Link.[Name==\"%s\"].State", cell_iface->netdev_intf);
        rv = amxb_get(ctx, amxc_string_get(&rel_path, 0), 0, &data, 1);
        if(rv != AMXB_STATUS_OK) {
            SAH_TRACEZ_ERROR(ME, "NetDev link[%s] not found", cell_iface->netdev_intf);
        } else {
            new_state = GETP_CHAR(&data, "0.0.State");
        }
    }
    if(new_state == NULL) {
        SAH_TRACEZ_ERROR(ME, "netdev status for %s could not be found", cell_iface->netdev_intf);
        new_state = "Error";
    }

    dm_cell_iface_update_status(cell_iface, new_state);

exit:
    amxc_string_clean(&rel_path);
    amxc_var_clean(&data);
}

/**
 * @brief callback function for when a new Link is added to NetDev or
 * the name of an existing link changes
 */
static void _netdev_new_link_added_cb(UNUSED const char* const sig_name,
                                      UNUSED const amxc_var_t* const data,
                                      void* const priv) {
    cell_iface_t* cell_iface = NULL;

    when_null_trace(priv, exit, ERROR, "private data should data");
    cell_iface = (cell_iface_t*) priv;

    SAH_TRACEZ_INFO(ME, "%s interface was added to NetDev", cell_iface->netdev_intf);
    netdev_link_get_initial_state(cell_iface, cellular_get_netdev_ctx());

exit:
    return;
}


/**
 * @brief Changes the objects status in the datamodel
 * @param cellular the pointer to cellular info structure
 * @param status char* value containing the NetDev state
 * @return amxd_status_ok when the all actions are applied, otherwise an other error code and no changes in the data model are done.
 */
amxd_status_t dm_cell_iface_update_status(cell_iface_t* cell_iface, const char* status) {
    amxd_status_t rv = amxd_status_invalid_function_argument;
    amxd_dm_t* dm = cellular_get_dm();
    amxd_trans_t trans;
    const char* new_status = NULL;

    SAH_TRACEZ_INFO(ME, "Updating status: %s", status);

    amxd_trans_init(&trans);

    when_null_trace(cell_iface, exit, ERROR, "cell_iface can not be NULL, can not change state");
    when_null_trace(cell_iface->object, exit, ERROR, "object should not be NULL, can not change state");
    when_str_empty(status, exit);

    if(strcmp(status, "NotPresent") == 0) {
        new_status = "NotPresent";
    } else if(strcmp(status, "Down") == 0) {
        new_status = "Down";
    } else if(strcmp(status, "LowerLayerDown") == 0) {
        new_status = "LowerLayerDown";
    } else if(strcmp(status, "Dormant") == 0) {
        new_status = "Dormant";
    } else if(strcmp(status, "Up") == 0) {
        new_status = "Up";
    } else if(strcmp(status, "Error") == 0) {
        new_status = "Error";
    } else {
        new_status = "Unknown";
    }

    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
    amxd_trans_select_object(&trans, cell_iface->object);
    amxd_trans_set_value(cstring_t, &trans, "Status", new_status);
    rv = amxd_trans_apply(&trans, dm);

    cell_iface->last_change = get_system_uptime();

    SAH_TRACEZ_INFO(ME, "New status: %s last_change:%d", new_status, cell_iface->last_change);

exit:
    amxd_trans_clean(&trans);
    return rv;
}

/**
 * @brief Initialize a new cell_iface structure
 * @param cell_iface pointer to cell_iface structure
 * @param cellularif_obj pointer to cellular interface object
 * @param name_intf internal interface name
 * @param netdev_intf corresponding NetDev interface name
 */
amxd_status_t cell_iface_new(cell_iface_t** cell_iface, amxd_object_t* cellif_obj, const char* name_intf,
                             const char* netdev_intf) {
    amxd_status_t rv = amxd_status_invalid_function_argument;
    amxc_var_t data;
    amxc_var_t ret;

    when_null_trace(cell_iface, exit, ERROR, "cell_iface can not be null, invalid argument");
    when_str_empty(name_intf, exit);
    when_str_empty(netdev_intf, exit);

    SAH_TRACEZ_INFO(ME, "allocating new cell_iface for name: %s netdev_name: %s", name_intf, netdev_intf);

    when_failed_trace(amxc_var_init(&data), exit, ERROR, "Failed to init data");
    when_failed_trace(amxc_var_init(&ret), exit, ERROR, "Failed to init ret");

    *cell_iface = (cell_iface_t*) calloc(1, sizeof(cell_iface_t));
    when_null_status(*cell_iface, exit, rv = amxd_status_out_of_mem);

    (*cell_iface)->last_change = get_system_uptime();
    (*cell_iface)->name_intf = (char*) calloc(1, 65);
    when_null_status((*cell_iface)->name_intf, clean, rv = amxd_status_out_of_mem);
    strncpy((*cell_iface)->name_intf, name_intf, 64);
    (*cell_iface)->netdev_intf = (char*) calloc(1, 65);
    when_null_status((*cell_iface)->netdev_intf, clean, rv = amxd_status_out_of_mem);
    strncpy((*cell_iface)->netdev_intf, netdev_intf, 64);
    (*cell_iface)->name_usim = (char*) calloc(1, 65);
    when_null_status((*cell_iface)->name_usim, clean, rv = amxd_status_out_of_mem);
    strcpy((*cell_iface)->name_usim, "");
    (*cell_iface)->name_bearer = (char*) calloc(1, 65);
    when_null_status((*cell_iface)->name_bearer, clean, rv = amxd_status_out_of_mem);
    strcpy((*cell_iface)->name_bearer, "");
    (*cell_iface)->object = cellif_obj;

    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &data, "InternalName", (*cell_iface)->name_intf);
    amxc_var_add_key(cstring_t, &data, "Name", (*cell_iface)->netdev_intf);

    SAH_TRACEZ_INFO(ME, "Executing function for name: %s netdev_name: %s", (*cell_iface)->name_intf, (*cell_iface)->netdev_intf);

    when_failed_trace(mod_cellular_execute_function((*cell_iface)->object, "create-cell-iface", &data, &ret),
                      clean, ERROR, "create-cell-iface failed");

    rv = amxd_status_ok;

clean:
    if(rv != amxd_status_ok) {
        free((*cell_iface)->name_bearer);
        free((*cell_iface)->name_usim);
        free((*cell_iface)->netdev_intf);
        free((*cell_iface)->name_intf);
        free(*cell_iface);
        *cell_iface = NULL;
    }

exit:
    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    return rv;
}

/**
 * @brief Cleanup a cell_iface structure
 * @param cell_iface pointer to the cell_iface structure
 */
amxd_status_t cell_iface_clean(cell_iface_t** cell_iface) {
    amxd_status_t rv = amxd_status_invalid_function_argument;
    amxc_var_t data;
    amxc_var_t ret;

    when_null_trace(cell_iface, exit, ERROR, "Passed argument is NULL");
    when_null_trace(*cell_iface, exit, ERROR, "cell_iface can not be null, invalid argument");

    when_failed_trace(amxc_var_init(&data), exit, ERROR, "Failed to init data");
    when_failed_trace(amxc_var_init(&ret), exit, ERROR, "Failed to init ret");

    SAH_TRACEZ_INFO(ME, "freeing cell_iface info for name: %s", (*cell_iface)->name_intf);

    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &data, "InternalName", (*cell_iface)->name_intf);

    when_failed_trace(mod_cellular_execute_function((*cell_iface)->object, "destroy-cell-iface", &data, &ret),
                      exit, ERROR, "destroy-cell-iface failed");

    amxb_subscription_delete(&(*cell_iface)->netdev_status_subscription);
    amxb_subscription_delete(&(*cell_iface)->netdev_new_link_subscription);
    free((*cell_iface)->name_bearer);
    free((*cell_iface)->name_usim);
    free((*cell_iface)->netdev_intf);
    free((*cell_iface)->name_intf);
    free(*cell_iface);
    *cell_iface = NULL;

    rv = amxd_status_ok;

exit:
    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    return rv;
}

static void client_flags_netmodel_cb(UNUSED const char* sig_name,
                                     const amxc_var_t* data,
                                     void* priv) {
    cell_iface_t* cell_iface = (cell_iface_t*) priv;
    amxc_var_t params;
    amxd_trans_t trans;
    bool ipv4 = true;
    bool ipv6 = false;
    bool enabled = true;

    when_null(data, exit);
//    when_null_trace(obj, exit, ERROR, "Could not get object");
//    cell_iface = (cell_iface_t*) obj->priv;
    when_null_trace(cell_iface, exit, ERROR, "Object private data is null");

    amxc_var_init(&params);
    amxd_trans_init(&trans);
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);

    //   amxd_object_get_params(obj, &params, amxd_dm_access_protected);
//    ipv4 = GET_BOOL(&params, "IPCPEnable");
//    ipv6 = GET_BOOL(&params, "IPv6CPEnable");
//    enabled = GET_BOOL(&params, "Enable");

    when_false(enabled, exit);
    when_false(ipv4 || ipv6, exit);

exit:
    amxd_trans_clean(&trans);
    amxc_var_clean(&params);
    return;
}

static void set_nm_ip_flag_query(cell_iface_t* cell_iface) {
    SAH_TRACEZ_IN(ME);
    amxc_string_t flags;
    amxc_var_t params;
    bool ipv4 = true;
    bool ipv6 = false;


    when_null(cell_iface, exit);
    when_null(cell_iface->netdev_intf, exit);

//    amxd_object_get_params(cell_iface->intf_obj, &params, amxd_dm_access_protected);
//    ipv4 = GET_BOOL(&params, "IPCPEnable");
//    ipv6 = GET_BOOL(&params, "IPv6CPEnable");
//    lowerlayer_intf = GET_CHAR(&params, "LowerLayers");

    when_false(ipv4 || ipv6, exit);

    amxc_var_init(&params);
    amxc_string_init(&flags, 0);

    amxc_string_set(&flags, "cellular");
    if(ipv4) {
        amxc_string_appendf(&flags, " %s", "ipv4");
    }
    if(ipv6) {
        amxc_string_appendf(&flags, " %s", "ipv6");
    }

    cell_iface->q_ip_flag = netmodel_openQuery_getIntfs((const char*) "Device.Ethernet.Link.6.",
                                                        "netdev-up", amxc_string_get(&flags, 0),
                                                        netmodel_traverse_up,
                                                        client_flags_netmodel_cb, (void*) cell_iface);
    if(cell_iface->q_ip_flag != NULL) {
        SAH_TRACEZ_INFO(ME, "Query to get IP state for intf %s ok", "Device.Ethernet.Link.6.");
    } else {
        SAH_TRACEZ_ERROR(ME, "Failed to add a query to netmodel to get IP state");
    }

exit:
    amxc_var_clean(&params);
    amxc_string_clean(&flags);
    SAH_TRACEZ_OUT(ME);
}

static void cleanup_nm_queries(cell_iface_t* cell_iface) {

    if(cell_iface->q_ip_flag != NULL) {
        netmodel_closeQuery(cell_iface->q_ip_flag);
        cell_iface->q_ip_flag = NULL;
    }
}

/**
 * @brief Enable or disable a cellular interface
 * @param cell_iface pointer to the cell_iface structure
 * @param enable Boolean to indicate whether the interface should be
 *               enabled or disabled
 * @return 0 in case of success, non 0 otherwise
 */
int cell_iface_set_enabled(cell_iface_t* cell_iface, bool enable) {
    int ret = -1;
    when_null_trace(cell_iface, exit, ERROR, "interface can not be null, invalid argument");

    ret = set_cell_iface_enabled(cell_iface, enable);

    if(enable) {
        set_nm_ip_flag_query(cell_iface);
    } else {
        cleanup_nm_queries(cell_iface);
    }

exit:
    return ret;
}

/**
 * @brief Create a new subscription on NetDev to listen to add events for this cell_iface instance
 * @param cell_iface pointer to the cell_iface_t structure where to store the subscription
 */
void netdev_link_added_subscription_new(cell_iface_t* cell_iface) {
    amxb_bus_ctx_t* ctx = NULL;
    amxc_string_t expr;

    amxc_string_init(&expr, 0);

    when_null(cell_iface, exit);
    when_null_trace(cell_iface->netdev_intf, exit, ERROR, "not a valid netdev interface");

    ctx = cellular_get_netdev_ctx();
    when_null_trace(ctx, exit, WARNING, "ctx not known, no subscription created");

    amxc_string_setf(&expr, "notification == 'dm:instance-added' && path == 'NetDev.Link.' " \
                     "&& parameters.Alias == '%s'", cell_iface->netdev_intf);

    amxb_subscription_new(&(cell_iface->netdev_new_link_subscription), ctx, "NetDev.Link.",
                          amxc_string_get(&expr, 0), _netdev_new_link_added_cb, cell_iface);
    when_null_trace(cell_iface->netdev_new_link_subscription, exit, WARNING, "failed to create subscription");

exit:
    amxc_string_clean(&expr);
    return;
}

/**
 * @brief Create a new subscription on NetDev that listens for changes to State
 * @param cell_iface pointer to the cell_iface info structure where to store the subscription
 */
void netdev_link_state_subscription_new(cell_iface_t* cell_iface) {
    amxb_bus_ctx_t* ctx = NULL;
    amxc_string_t expr;

    amxc_string_init(&expr, 0);

    when_null(cell_iface, exit);
    when_str_empty_trace(cell_iface->netdev_intf, exit, ERROR, "not a valid netdev interface");

    ctx = cellular_get_netdev_ctx();
    when_null_trace(ctx, exit, WARNING, "ctx not known, no subscription created");

    amxc_string_setf(&expr, "eobject == 'NetDev.Link.[%s].' && "
                     "contains('parameters.State')", cell_iface->netdev_intf);
    if(cell_iface->netdev_status_subscription != NULL) {
        amxb_subscription_delete(&(cell_iface->netdev_status_subscription));
    }

    amxb_subscription_new(&(cell_iface->netdev_status_subscription), ctx, "NetDev.Link.",
                          amxc_string_get(&expr, 0), _netdev_link_state_cb, cell_iface);
    when_null_trace(cell_iface->netdev_status_subscription, exit, WARNING, "failed to create subscription");
    netdev_link_get_initial_state(cell_iface, ctx);

exit:
    amxc_string_clean(&expr);
    return;
}

uint32_t get_system_uptime(void) {
    uint32_t uptime = 0;
    struct sysinfo info;
    when_failed_trace(sysinfo(&info), exit, ERROR, "Could not read total uptime of the system");
    uptime = info.uptime;
exit:
    return uptime;
}
