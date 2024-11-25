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

#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "mod_cellular-dummy.h"

#define ME "dummy"

static amxc_llist_t* dummy_cell_ifaces = NULL;

static int init_dummy_cell_iface(dummy_cell_iface_t* cell_iface, const char* name_intf, const char* netdev_name) {
    int rv = -1;

    SAH_TRACEZ_INFO(ME, "initializing dummy cell iface for name: %s", name_intf);
    when_null_trace(cell_iface, exit, ERROR, "interface can not be null, invalid argument");
    when_str_empty(name_intf, exit);

    if(!strcmp("Modem/0", name_intf)) {
        cell_iface->enable = true;
        strcpy(cell_iface->status, "Up");
        strcpy(cell_iface->name, name_intf);
        strcpy(cell_iface->netdev_name, netdev_name);
        strcpy(cell_iface->imei, "863781016084494");
        strcpy(cell_iface->supported_access_tech, "GPRS,EDGE,UMTS,LTE");
        strcpy(cell_iface->preferred_access_tech, "LTE");
        strcpy(cell_iface->current_access_tech, "LTE");
        strcpy(cell_iface->available_networks, "Orange,Raspberry,Peach");
        strcpy(cell_iface->network_requested, "Orange");
        strcpy(cell_iface->network_in_use, "Orange");
        cell_iface->signal_quality_polling_rate = 30;
        cell_iface->rssi = -30;
        cell_iface->rsrp = -50;
        cell_iface->rsrq = -5;
        cell_iface->upstream_max_bitrate = 50000;
        cell_iface->downstream_max_bitrate = 100000;
        strcpy(cell_iface->usim.name, "SIM/0");
        strcpy(cell_iface->usim.status, "Valid");
        strcpy(cell_iface->usim.imsi, "206102300806160");
        strcpy(cell_iface->usim.iccid, "89320299220208006010");
        strcpy(cell_iface->usim.msisdn, "206102300806160");
        strcpy(cell_iface->usim.pin_check, "Reboot");
        strcpy(cell_iface->usim.pin, "1234");
        strcpy(cell_iface->bearer.name, "Bearer/0");
        strcpy(cell_iface->bearer.ipv4_addr, "10.0.0.10");
        strcpy(cell_iface->bearer.ipv4_subnetmask, "255.255.255.128");
        strcpy(cell_iface->bearer.dns_servers, "10.0.0.2");
    } else if(!strcmp("Modem/1", name_intf)) {
        cell_iface->enable = true;
        strcpy(cell_iface->status, "Up");
        strcpy(cell_iface->name, name_intf);
        strcpy(cell_iface->netdev_name, netdev_name);
        strcpy(cell_iface->imei, "863781016084495");
        strcpy(cell_iface->supported_access_tech, "GPRS,EDGE,UMTS,LTE");
        strcpy(cell_iface->preferred_access_tech, "Auto");
        strcpy(cell_iface->current_access_tech, "UMTS");
        strcpy(cell_iface->available_networks, "Orange,Blueberry,Apple");
        strcpy(cell_iface->network_requested, "Blueberry");
        strcpy(cell_iface->network_in_use, "Blueberry");
        cell_iface->signal_quality_polling_rate = 60;
        cell_iface->rssi = -60;
        cell_iface->rsrp = -140;
        cell_iface->rsrq = -5;
        cell_iface->upstream_max_bitrate = 128;
        cell_iface->downstream_max_bitrate = 384;
        strcpy(cell_iface->usim.name, "SIM/1");
        strcpy(cell_iface->usim.status, "Available");
        strcpy(cell_iface->usim.imsi, "206102300806161");
        strcpy(cell_iface->usim.iccid, "89320299220208006011");
        strcpy(cell_iface->usim.msisdn, "206102300806161");
        strcpy(cell_iface->usim.pin_check, "OnNetworkAccess");
        strcpy(cell_iface->usim.pin, "4321");
        strcpy(cell_iface->bearer.name, "Bearer/1");
        strcpy(cell_iface->bearer.ipv4_addr, "10.0.0.20");
        strcpy(cell_iface->bearer.ipv4_subnetmask, "255.255.255.128");
        strcpy(cell_iface->bearer.dns_servers, "10.0.0.2");
    } else {
        SAH_TRACEZ_ERROR(ME, "Unable to initialize cell interface with name: %s netdev: %s", name_intf, netdev_name);
        goto exit;
    }

    rv = 0;

exit:
    return rv;
}

int dummy_iface_create(UNUSED const char* function_name,
                       amxc_var_t* args,
                       UNUSED amxc_var_t* ret) {
    int retval = -1;
    const char* if_name = NULL;
    const char* netdev_name = NULL;

    when_null_trace(args, exit, ERROR, "Passed args is NULL");

    when_failed_trace((amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE), exit, ERROR,
                      "args is not an htable");
    if_name = GET_CHAR(args, "InternalName");
    when_null_trace(if_name, exit, ERROR, "Passed interface name is NULL");

    netdev_name = GET_CHAR(args, "Name");
    when_null_trace(netdev_name, exit, ERROR, "Passed netdev interface name is NULL");

    SAH_TRACEZ_INFO(ME, "creating dummy cell iface info for name: %s netdev:%s", if_name, netdev_name);

    dummy_cell_iface_t* cell_iface = calloc(1, sizeof(dummy_cell_iface_t));
    when_null_trace(cell_iface, exit, ERROR, "Unable to allocate memory");

    retval = init_dummy_cell_iface(cell_iface, if_name, netdev_name);
    when_failed_trace(retval, clean, ERROR, "Failed to initialize dummy cell interface %s: netdev:%s", if_name, netdev_name);

    amxc_llist_append(dummy_cell_ifaces, &cell_iface->it);

    SAH_TRACEZ_NOTICE(ME, "allocated dummy cell iface for %s netdev %s", if_name, netdev_name);

    retval = 0;

clean:
    if(retval != 0) {
        free(cell_iface);
    }
exit:
    return retval;
}


static void dummy_iface_delete(amxc_llist_it_t* it) {
    dummy_cell_iface_t* cell_iface = amxc_container_of(it, dummy_cell_iface_t, it);
    SAH_TRACEZ_NOTICE(ME, "deallocating dummy cell iface for %s", cell_iface->name);
    free(cell_iface);
}


static dummy_cell_iface_t* find_dummy_cell_iface_by_name(const char* ifname) {
    dummy_cell_iface_t* cell_iface;

    amxc_llist_for_each(it, dummy_cell_ifaces) {
        cell_iface = amxc_container_of(it, dummy_cell_iface_t, it);
        if(!strcmp(cell_iface->name, ifname)) {
            return cell_iface;
        }
    }
    return NULL;
}

int dummy_iface_destroy(UNUSED const char* function_name,
                        amxc_var_t* args,
                        UNUSED amxc_var_t* ret) {
    int retval = -1;
    const char* if_name = NULL;

    when_null_trace(args, exit, ERROR, "Passed args is NULL");

    when_failed_trace((amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE), exit, ERROR,
                      "args is not an htable");
    if_name = GET_CHAR(args, "InternalName");
    when_null_trace(if_name, exit, ERROR, "Passed interface name is NULL");

    SAH_TRACEZ_INFO(ME, "destroy dummy cell iface for name: %s", if_name);

    dummy_cell_iface_t* cell_iface = find_dummy_cell_iface_by_name(if_name);
    when_null_trace(cell_iface, exit, ERROR, "Dummy interface is not found");

    SAH_TRACEZ_NOTICE(ME, "%s:Remove from the list and free memory", if_name);
    amxc_llist_it_clean(&cell_iface->it, dummy_iface_delete);

    retval = 0;

exit:
    return retval;
}

int dummy_iface_destroy_all(UNUSED const char* function_name,
                            UNUSED amxc_var_t* args,
                            UNUSED amxc_var_t* ret) {
    SAH_TRACEZ_NOTICE(ME, "Destroy all dummy cell interfaces");
    amxc_llist_delete(&dummy_cell_ifaces, dummy_iface_delete);

    return 0;
}

int dummy_iface_set(UNUSED const char* function_name,
                    amxc_var_t* args,
                    UNUSED amxc_var_t* ret) {
    int retval = -1;
    const char* if_name = NULL;
    dummy_cell_iface_t* cell_iface = NULL;

    when_null_trace(args, exit, ERROR, "Passed args is NULL");
    when_failed_trace((amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE), exit, ERROR,
                      "args is not an htable");
    if_name = GET_CHAR(args, "InternalName");
    when_null_trace(if_name, exit, ERROR, "Passed interface name is NULL");

    cell_iface = find_dummy_cell_iface_by_name(if_name);
    when_null_trace(cell_iface, exit, ERROR, "Unable to find a dummy iface by name");

    SAH_TRACEZ_INFO(ME, "Setting for interface: %s", cell_iface->name);

    if(GET_ARG(args, "Enable")) {
        cell_iface->enable = GET_BOOL(args, "Enable");
        if(cell_iface->enable) {
            strcpy(cell_iface->status, "Up");
        } else {
            strcpy(cell_iface->status, "Down");
        }
        SAH_TRACEZ_INFO(ME, "Set enable=%d", cell_iface->enable);
    } else if(GET_ARG(args, "X_PRPL-COM_SignalQualityPollingRate")) {
        cell_iface->signal_quality_polling_rate = GET_UINT32(args, "X_PRPL-COM_SignalQualityPollingRate");
        SAH_TRACEZ_INFO(ME, "Set signal_quality_polling_rate=%u", cell_iface->signal_quality_polling_rate);
    } else if(GET_ARG(args, "PreferredAccessTechnology")) {
        strncpy(cell_iface->preferred_access_tech, GET_CHAR(args, "PreferredAccessTechnology"), 127);
        SAH_TRACEZ_INFO(ME, "Set preferred_access_tech=%s", cell_iface->preferred_access_tech);
    } else if(GET_ARG(args, "NetworkRequested")) {
        strncpy(cell_iface->network_requested, GET_CHAR(args, "NetworkRequested"), 64);
        SAH_TRACEZ_INFO(ME, "Set network_requested=%s", cell_iface->network_requested);
    }

    retval = 0;

exit:
    return retval;
}

int dummy_iface_retrieve(UNUSED const char* function_name,
                         amxc_var_t* args,
                         amxc_var_t* ret) {
    int retval = -1;
    const char* if_name = NULL;
    dummy_cell_iface_t* cell_iface = NULL;

    when_null(ret, exit);
    when_null_trace(args, exit, ERROR, "Passed args is NULL");
    when_failed_trace((amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE), exit, ERROR,
                      "args is not an htable");

    if_name = GET_CHAR(args, "InternalName");
    when_null_trace(if_name, exit, ERROR, "Passed interface name is NULL");

    cell_iface = find_dummy_cell_iface_by_name(if_name);
    when_null_trace(cell_iface, exit, ERROR, "Unable to find a dummy iface by name");

    SAH_TRACEZ_INFO(ME, "get data for %s", cell_iface->name);

    amxc_var_set_type(ret, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(bool, ret, "Enable", cell_iface->enable);
    amxc_var_add_key(cstring_t, ret, "Status", cell_iface->status);
    amxc_var_add_key(cstring_t, ret, "IMEI", cell_iface->imei);
    amxc_var_add_key(cstring_t, ret, "SupportedAccessTechnologies", cell_iface->supported_access_tech);
    amxc_var_add_key(cstring_t, ret, "PreferredAccessTechnology", cell_iface->preferred_access_tech);
    amxc_var_add_key(cstring_t, ret, "CurrentAccessTechnology", cell_iface->current_access_tech);
    amxc_var_add_key(cstring_t, ret, "AvailableNetworks", cell_iface->available_networks);
    amxc_var_add_key(cstring_t, ret, "NetworkRequested", cell_iface->network_requested);
    amxc_var_add_key(cstring_t, ret, "NetworkInUse", cell_iface->network_in_use);
    amxc_var_add_key(uint32_t, ret, "X_PRPL-COM_SignalQualityPollingRate", cell_iface->signal_quality_polling_rate);
    amxc_var_add_key(int32_t, ret, "RSSI", cell_iface->rssi);
    amxc_var_add_key(int32_t, ret, "RSRP", cell_iface->rsrp);
    amxc_var_add_key(int32_t, ret, "RSRQ", cell_iface->rsrq);
    amxc_var_add_key(uint32_t, ret, "UpstreamMaxBitRate", cell_iface->upstream_max_bitrate);
    amxc_var_add_key(uint32_t, ret, "DownstreamMaxBitRate", cell_iface->downstream_max_bitrate);

    retval = 0;

exit:
    return retval;
}

static dummy_cell_usim_t* find_dummy_cell_usim_by_name(const char* usim_name) {
    dummy_cell_iface_t* cell_iface;

    amxc_llist_for_each(it, dummy_cell_ifaces) {
        cell_iface = amxc_container_of(it, dummy_cell_iface_t, it);
        if(!strcmp(cell_iface->usim.name, usim_name)) {
            return &cell_iface->usim;
        }
    }
    return NULL;
}

int dummy_usim_set(UNUSED const char* function_name,
                   amxc_var_t* args,
                   UNUSED amxc_var_t* ret) {
    int retval = -1;
    const char* usim_name = NULL;
    dummy_cell_usim_t* cell_usim = NULL;

    when_null_trace(args, exit, ERROR, "Passed args is NULL");
    when_failed_trace((amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE), exit, ERROR,
                      "args is not an htable");
    usim_name = GET_CHAR(args, "InternalName");
    when_null_trace(usim_name, exit, ERROR, "Passed interface name is NULL");

    cell_usim = find_dummy_cell_usim_by_name(usim_name);
    when_null_trace(cell_usim, exit, ERROR, "Unable to find a dummy usim by name");

    SAH_TRACEZ_INFO(ME, "Setting for USIM %s", cell_usim->name);

    if(GET_ARG(args, "PINCheck")) {
        strncpy(cell_usim->pin_check, GET_CHAR(args, "PINCheck"), 15);
        SAH_TRACEZ_INFO(ME, "Set pin_check=%s", cell_usim->pin_check);
    }
    if(GET_ARG(args, "PIN")) {
        strncpy(cell_usim->pin, GET_CHAR(args, "PIN"), 4);
        SAH_TRACEZ_INFO(ME, "Set pin=%s", cell_usim->pin);
    }

    retval = 0;

exit:
    return retval;
}

int dummy_usim_retrieve(UNUSED const char* function_name,
                        amxc_var_t* args,
                        amxc_var_t* ret) {
    int retval = -1;
    const char* usim_name = NULL;
    dummy_cell_usim_t* cell_usim = NULL;

    when_null(ret, exit);
    when_null_trace(args, exit, ERROR, "Passed args is NULL");
    when_failed_trace((amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE), exit, ERROR,
                      "args is not an htable");

    usim_name = GET_CHAR(args, "InternalName");
    when_null_trace(usim_name, exit, ERROR, "Passed usim name is NULL");

    cell_usim = find_dummy_cell_usim_by_name(usim_name);
    when_null_trace(cell_usim, exit, ERROR, "Unable to find a dummy usim by name");

    SAH_TRACEZ_INFO(ME, "get data for %s", cell_usim->name);

    amxc_var_set_type(ret, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, ret, "Status", cell_usim->status);
    amxc_var_add_key(cstring_t, ret, "IMSI", cell_usim->imsi);
    amxc_var_add_key(cstring_t, ret, "ICCID", cell_usim->iccid);
    amxc_var_add_key(cstring_t, ret, "MSISDN", cell_usim->msisdn);
    amxc_var_add_key(cstring_t, ret, "PINCheck", cell_usim->pin_check);
    amxc_var_add_key(cstring_t, ret, "PIN", cell_usim->pin);

    retval = 0;

exit:
    return retval;
}

static dummy_cell_bearer_t* find_dummy_cell_bearer_by_name(const char* bearer_name) {
    dummy_cell_iface_t* cell_iface;

    amxc_llist_for_each(it, dummy_cell_ifaces) {
        cell_iface = amxc_container_of(it, dummy_cell_iface_t, it);
        if(!strcmp(cell_iface->bearer.name, bearer_name)) {
            return &cell_iface->bearer;
        }
    }
    return NULL;
}

int dummy_bearer_retrieve(UNUSED const char* function_name,
                          amxc_var_t* args,
                          amxc_var_t* ret) {
    int retval = -1;
    const char* bearer_name = NULL;
    dummy_cell_bearer_t* cell_bearer = NULL;

    when_null(ret, exit);
    when_null_trace(args, exit, ERROR, "Passed args is NULL");
    when_failed_trace((amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE), exit, ERROR,
                      "args is not an htable");

    bearer_name = GET_CHAR(args, "InternalName");
    when_null_trace(bearer_name, exit, ERROR, "Passed bearer name is NULL");

    cell_bearer = find_dummy_cell_bearer_by_name(bearer_name);
    when_null_trace(cell_bearer, exit, ERROR, "Unable to find a dummy bearer by name");

    SAH_TRACEZ_INFO(ME, "get data for %s", cell_bearer->name);

    amxc_var_set_type(ret, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, ret, "IPAddress", cell_bearer->ipv4_addr);
    amxc_var_add_key(cstring_t, ret, "SubnetMask", cell_bearer->ipv4_subnetmask);
    amxc_var_add_key(cstring_t, ret, "DNSServers", cell_bearer->dns_servers);

    retval = 0;

exit:
    return retval;
}

static AMXM_CONSTRUCTOR dummy_module_start(void) {
    amxm_shared_object_t* so = amxm_so_get_current();
    amxm_module_t* mod = NULL;

    amxc_llist_new(&dummy_cell_ifaces);

    amxm_module_register(&mod, so, MOD_CELLULAR_CTRL);
    amxm_module_add_function(mod, "create-cell-iface", dummy_iface_create);
    amxm_module_add_function(mod, "destroy-cell-iface", dummy_iface_destroy);
    amxm_module_add_function(mod, "destroy-all-cell-ifaces", dummy_iface_destroy_all);
    amxm_module_add_function(mod, "set-cell-iface-info", dummy_iface_set);
    amxm_module_add_function(mod, "retrieve-cell-iface-info", dummy_iface_retrieve);
    amxm_module_add_function(mod, "set-cell-usim-info", dummy_usim_set);
    amxm_module_add_function(mod, "retrieve-cell-usim-info", dummy_usim_retrieve);
    amxm_module_add_function(mod, "retrieve-cell-bearer-info", dummy_bearer_retrieve);

    SAH_TRACEZ_NOTICE(ME, "Module loaded");

    return 0;
}

static AMXM_DESTRUCTOR dummy_module_stop(void) {

    SAH_TRACEZ_NOTICE(ME, "Module stopped");

    amxc_llist_delete(&dummy_cell_ifaces, dummy_iface_delete);
    return 0;
}
