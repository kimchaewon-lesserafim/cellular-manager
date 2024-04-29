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

#include <stdlib.h>
#include <string.h>

#include <sys/ioctl.h>
#include <errno.h>
#include <net/if.h>
#include <linux/sockios.h>
#include <linux/if_vlan.h>

#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "cellular_priv.h"
#include "cellular_actions.h"
#include "cellular_utils.h"

#include "cellular_soc_utils.h"

#define ME "utils"

/**
 * Definition for the Cellular interface parameters
 */
static const char* CellIfParams[] = {
    "Enable",
    "Status",
    "IMEI",
    "SupportedAccessTechnologies",
    "PreferredAccessTechnology",
    "CurrentAccessTechnology",
    "AvailableNetworks",
    "NetworkRequested",
    "NetworkInUse",
    "X_PRPL-COM_SignalQualityPollingRate",
    "RSSI",
    "RSRP",
    "RSRQ",
    "UpstreamMaxBitRate",
    "DownstreamMaxBitRate",
    NULL
};

/**
 * Definition for the USIM parameters
 */
static const char* USIMParams[] = {
    "Status",
    "IMSI",
    "ICCID",
    "MSISDN",
    "PINCheck",
    "PIN",
    NULL
};

/**
 * Definition for the Bearer parameters
 */
static const char* BearerParams[] = {
    "IPAddress",
    "SubnetMask",
    "DNSServers",
    NULL
};

static const char* get_cellular_ctrl(void) {
    amxd_dm_t* dm = cellular_get_dm();
    amxd_object_t* cellular_obj = amxd_dm_findf(dm, "Cellular");
    const amxc_var_t* cellular_ctrl = amxd_object_get_param_value(cellular_obj, "CellularController");

    const char* cellular_ctrl_name = NULL;

    if(cellular_mods_are_loaded()) {
        cellular_ctrl_name = GET_CHAR(cellular_ctrl, NULL);
    } else {
        cellular_ctrl_name = DUMMY_CELLULAR_MOD_NAME;
    }

    return cellular_ctrl_name;
}


int mod_cellular_execute_function(amxd_object_t* cellular_obj, const char* function, amxc_var_t* data, amxc_var_t* ret) {
    const char* cellular_ctrl = NULL;
    int rv = -1;

    when_str_empty(function, exit);
    when_null_trace(cellular_obj, exit, ERROR, "can not execute %s, no object given", function);

    cellular_ctrl = get_cellular_ctrl();
    SAH_TRACEZ_INFO(ME, "%s -> call implementation (controller = '%s')", function, cellular_ctrl);
    rv = amxm_execute_function(cellular_ctrl, MOD_CELLULAR_CTRL, function, data, ret);
    when_failed_trace(rv, exit, ERROR, "amxm_execute_function failed");

exit:
    return rv;
}

static void cellular_info_fill(amxd_object_t* cell_obj, const char* params[], amxc_var_t* cell_entry) {
    amxd_param_t* param = NULL;
    uint32_t type = 0;
    int status = 0;

    for(int i = 0; params[i] != NULL; i++) {
        param = amxd_object_get_param_def(cell_obj, params[i]);
        type = amxc_var_type_of(&param->value);
        status = amxc_var_convert(&param->value, GET_ARG(cell_entry, params[i]), type);
        when_failed_trace(status, exit, ERROR, "failed to set parameter %s", params[i]);
    }

exit:
    return;
}

amxd_object_t* cell_iface_info_fetch(amxd_object_t* object) {
    amxc_var_t data;
    amxc_var_t ret;
    cell_iface_t* cell_iface = NULL;

    when_null_trace(object, exit, ERROR, "object is NULL");
    when_failed_trace(amxc_var_init(&ret), exit, ERROR, "Failed to init ret");
    when_failed_trace(amxc_var_init(&data), exit, ERROR, "Failed to init data");

    cell_iface = (cell_iface_t*) object->priv;
    when_null_trace(cell_iface, exit, INFO, "cell_iface is still NULL");
    when_null_trace(cell_iface->name_intf, exit, ERROR, "Internal interface name must be set");


    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &data, "InternalName", cell_iface->name_intf);

    SAH_TRACEZ_INFO(ME, "%s, fetching data for InternalName:%s", amxd_object_get_name(object, AMXD_OBJECT_NAMED), cell_iface->name_intf);

    when_failed_trace(mod_cellular_execute_function(object, "retrieve-cell-iface-info", &data, &ret),
                      exit, ERROR, "retrieve-cell-iface-info failed");
    cellular_info_fill(object, CellIfParams, &ret);

exit:
    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    return object;
}

amxd_object_t* cell_iface_info_push(amxd_object_t* object, amxd_param_t* const param, const amxc_var_t* const new_value) {
    amxc_var_t data;
    amxc_var_t ret;
    cell_iface_t* cell_iface = NULL;

    when_null_trace(object, exit, ERROR, "object is NULL");
    when_failed_trace(amxc_var_init(&ret), exit, ERROR, "Failed to init ret");
    when_failed_trace(amxc_var_init(&data), exit, ERROR, "Failed to init data");

    cell_iface = (cell_iface_t*) object->priv;
    when_null_trace(cell_iface, exit, INFO, "cell_iface is still NULL");
    when_null_trace(cell_iface->name_intf, exit, ERROR, "Internal interface name must be set");
    when_null_trace(param, exit, ERROR, "Passed param argument is NULL");
    when_null_trace(new_value, exit, ERROR, "Passed new_value argument is NULL");

    SAH_TRACEZ_INFO(ME, "%s, Setting %s", amxd_object_get_name(object, AMXD_OBJECT_NAMED), param->name);

    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &data, "InternalName", cell_iface->name_intf);

    if(!strcmp(param->name, "Enable")) {
        amxd_dm_t* dm = cellular_get_dm();
        amxd_object_t* ap_obj = amxd_dm_findf(dm, "Cellular.AccessPoint.1.");
        if(!ap_obj) {
            SAH_TRACEZ_ERROR(ME, "%s is null", amxd_object_get_name(ap_obj, AMXD_OBJECT_NAMED));
        }
        const amxc_var_t* apn = amxd_object_get_param_value(ap_obj, "APN");
        const amxc_var_t* user = amxd_object_get_param_value(ap_obj, "Username");
        const amxc_var_t* pass = amxd_object_get_param_value(ap_obj, "Password");
        const amxc_var_t* proxy = amxd_object_get_param_value(ap_obj, "Proxy");
        const amxc_var_t* port = amxd_object_get_param_value(ap_obj, "ProxyPort");
        SAH_TRACEZ_INFO(ME, "Passing APN %s user:%s pass:%s proxy:%s:%u", amxc_var_dyncast(cstring_t, apn),
                        amxc_var_dyncast(cstring_t, user), amxc_var_dyncast(cstring_t, pass),
                        amxc_var_dyncast(cstring_t, proxy), amxc_var_dyncast(uint32_t, port));

        amxc_var_add_key(bool, &data, "Enable", amxc_var_dyncast(bool, new_value));
        amxc_var_add_key(cstring_t, &data, "APN", amxc_var_dyncast(cstring_t, apn));
        amxc_var_add_key(cstring_t, &data, "UserName", amxc_var_dyncast(cstring_t, user));
        amxc_var_add_key(cstring_t, &data, "Password", amxc_var_dyncast(cstring_t, pass));
        amxc_var_add_key(cstring_t, &data, "Proxy", amxc_var_dyncast(cstring_t, proxy));
        amxc_var_add_key(uint32_t, &data, "ProxyPort", amxc_var_dyncast(uint32_t, port));
    } else if(!strcmp(param->name, "X_PRPL-COM_SignalQualityPollingRate")) {
        amxc_var_add_key(uint32_t, &data, "X_PRPL-COM_SignalQualityPollingRate", amxc_var_dyncast(uint32_t, new_value));
    } else if(!strcmp(param->name, "PreferredAccessTechnology")) {
        amxc_var_add_key(cstring_t, &data, "PreferredAccessTechnology", amxc_var_dyncast(cstring_t, new_value));
    } else if(!strcmp(param->name, "NetworkRequested")) {
        amxc_var_add_key(cstring_t, &data, "NetworkRequested", amxc_var_dyncast(cstring_t, new_value));
    }

    when_failed_trace(mod_cellular_execute_function(object, "set-cell-iface-info", &data, &ret),
                      exit, ERROR, "set-cell-iface-info failed");
exit:
    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    return object;
}


amxd_object_t* cell_usim_info_fetch(amxd_object_t* object) {
    amxc_var_t data;
    amxc_var_t ret;
    cell_iface_t* cell_iface = NULL;

    when_null_trace(object, exit, ERROR, "object is NULL");
    when_failed_trace(amxc_var_init(&ret), exit, ERROR, "Failed to init ret");
    when_failed_trace(amxc_var_init(&data), exit, ERROR, "Failed to init data");
    amxd_object_t* obj_cell_if = amxd_object_get_parent(object);
    cell_iface = (cell_iface_t*) obj_cell_if->priv;
    when_null_trace(cell_iface, exit, INFO, "cell_iface is still NULL");
    when_null_trace(cell_iface->name_usim, exit, ERROR, "Internal USIM name must be set");

    SAH_TRACEZ_INFO(ME, "%s, fetching usim data", amxd_object_get_name(object, AMXD_OBJECT_NAMED));

    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &data, "InternalName", cell_iface->name_usim);

    when_failed_trace(mod_cellular_execute_function(object, "retrieve-cell-usim-info", &data, &ret),
                      exit, ERROR, "retrieve-usim-cell-info failed");
    cellular_info_fill(object, USIMParams, &ret);

exit:
    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    return object;
}

amxd_object_t* cell_usim_info_push(amxd_object_t* object, amxd_param_t* const param, const amxc_var_t* const new_value) {
    amxc_var_t data;
    amxc_var_t ret;
    cell_iface_t* cell_iface = NULL;

    when_null_trace(object, exit, ERROR, "object is NULL");
    when_failed_trace(amxc_var_init(&ret), exit, ERROR, "Failed to init ret");
    when_failed_trace(amxc_var_init(&data), exit, ERROR, "Failed to init data");
    amxd_object_t* obj_cell_if = amxd_object_get_parent(object);
    cell_iface = (cell_iface_t*) obj_cell_if->priv;

    when_null_trace(cell_iface, exit, INFO, "cell_iface info is still NULL");
    when_null_trace(cell_iface->name_usim, exit, ERROR, "Internal USIM name must be set");
    when_null_trace(param, exit, ERROR, "Passed param argument is NULL");
    when_null_trace(new_value, exit, ERROR, "Passed new_value argument is NULL");

    SAH_TRACEZ_INFO(ME, "%s, Setting %s", amxd_object_get_name(object, AMXD_OBJECT_NAMED), param->name);

    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &data, "InternalName", cell_iface->name_usim);

    if(!strcmp(param->name, "PINCheck")) {
        amxc_var_add_key(cstring_t, &data, "PINCheck", amxc_var_dyncast(cstring_t, new_value));
    } else if(!strcmp(param->name, "PIN")) {
        amxc_var_add_key(cstring_t, &data, "PIN", amxc_var_dyncast(cstring_t, new_value));
    }

    when_failed_trace(mod_cellular_execute_function(object, "set-cell-usim-info", &data, &ret),
                      exit, ERROR, "set-cell-usim-info failed");
exit:
    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    return object;
}

amxd_object_t* cell_bearer_info_fetch(amxd_object_t* object) {
    amxc_var_t data;
    amxc_var_t ret;
    cell_iface_t* cell_iface = NULL;

    when_null_trace(object, exit, ERROR, "object is NULL");
    when_failed_trace(amxc_var_init(&ret), exit, ERROR, "Failed to init ret");
    when_failed_trace(amxc_var_init(&data), exit, ERROR, "Failed to init data");
    amxd_object_t* obj_cell_if = amxd_object_get_parent(object);
    cell_iface = (cell_iface_t*) obj_cell_if->priv;
    when_null_trace(cell_iface, exit, INFO, "cell_iface is still NULL");
    when_null_trace(cell_iface->name_bearer, exit, ERROR, "Internal bearer name must be set");

    SAH_TRACEZ_INFO(ME, "%s, fetching bearer data", amxd_object_get_name(object, AMXD_OBJECT_NAMED));

    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &data, "InternalName", cell_iface->name_bearer);

    when_failed_trace(mod_cellular_execute_function(object, "retrieve-cell-bearer-info", &data, &ret),
                      exit, ERROR, "retrieve-bearer-cell-info failed");
    cellular_info_fill(object, BearerParams, &ret);

exit:
    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    return object;
}

static int set_netdev_if_enabled(const char* name, bool enable) {
    int rv = -1;
    int fd = -1;
    struct ifreq ifreq;

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if(fd < 0) {
        SAH_TRACEZ_ERROR(ME, "creation of socket failed with error: %s", strerror(errno));
        rv = 2;
        goto exit;
    }

    strncpy(ifreq.ifr_name, name, IF_NAMESIZE);
    ifreq.ifr_name[IF_NAMESIZE - 1] = '\0';
    SAH_TRACEZ_INFO(ME, "Set netdev_if \"%s\" %s", name, enable ? "up" : "down");
    if(ioctl(fd, SIOCGIFFLAGS, &ifreq) == -1) {
        SAH_TRACEZ_ERROR(ME, "Get flags of netdev if \"%s\" failed: %d (%s)", name, errno, strerror(errno));
        rv = 2;
        goto exit;
    }

    if(enable) {
        ifreq.ifr_flags |= (IFF_UP | IFF_NOARP);
    } else {
        ifreq.ifr_flags &= ~(IFF_UP | IFF_NOARP);
    }

    if(ioctl(fd, SIOCSIFFLAGS, &ifreq) == -1) {
        SAH_TRACEZ_ERROR(ME, "Get flags of netdev if \"%s\" failed: %d (%s)", name, errno, strerror(errno));
        rv = 3;
        goto exit;
    }
    rv = 0;

exit:
    close(fd);
    return rv;
}

int set_cell_iface_enabled(cell_iface_t* cell_iface, bool enable) {
    int rv = -1;
    amxc_var_t data;
    amxc_var_t ret;

    when_failed_trace(amxc_var_init(&ret), exit, ERROR, "Failed to init ret");
    when_failed_trace(amxc_var_init(&data), exit, ERROR, "Failed to init data");

    when_null_trace(cell_iface, exit, ERROR, "Passed cell_iface info is NULL");
    when_null_trace(cell_iface->object, exit, ERROR, "cell_iface object is NULL");
    when_null_trace(cell_iface->name_intf, exit, ERROR, "Internal interface name must be set");

    SAH_TRACEZ_INFO(ME, "%s, Setting %s", amxd_object_get_name(cell_iface->object, AMXD_OBJECT_NAMED), enable ? "enabled" : "disabled");

    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &data, "InternalName", cell_iface->name_intf);
    amxc_var_add_key(bool, &data, "Enable", enable);

    amxd_dm_t* dm = cellular_get_dm();
    amxd_object_t* ap_obj = amxd_dm_findf(dm, "Cellular.AccessPoint.1.");
    if(!ap_obj) {
        SAH_TRACEZ_ERROR(ME, "%s is null", amxd_object_get_name(ap_obj, AMXD_OBJECT_NAMED));
    }
    const amxc_var_t* apn = amxd_object_get_param_value(ap_obj, "APN");
    const amxc_var_t* user = amxd_object_get_param_value(ap_obj, "Username");
    const amxc_var_t* pass = amxd_object_get_param_value(ap_obj, "Password");
    const amxc_var_t* proxy = amxd_object_get_param_value(ap_obj, "Proxy");
    const amxc_var_t* port = amxd_object_get_param_value(ap_obj, "ProxyPort");
    SAH_TRACEZ_INFO(ME, "Passing APN %s user:%s pass:%s proxy:%s:%u", amxc_var_dyncast(cstring_t, apn),
                    amxc_var_dyncast(cstring_t, user), amxc_var_dyncast(cstring_t, pass),
                    amxc_var_dyncast(cstring_t, proxy), amxc_var_dyncast(uint32_t, port));

    amxc_var_add_key(cstring_t, &data, "APN", amxc_var_dyncast(cstring_t, apn));
    amxc_var_add_key(cstring_t, &data, "UserName", amxc_var_dyncast(cstring_t, user));
    amxc_var_add_key(cstring_t, &data, "Password", amxc_var_dyncast(cstring_t, pass));
    amxc_var_add_key(cstring_t, &data, "Proxy", amxc_var_dyncast(cstring_t, proxy));
    amxc_var_add_key(uint32_t, &data, "ProxyPort", amxc_var_dyncast(uint32_t, port));

    when_failed_trace(mod_cellular_execute_function(cell_iface->object, "set-cell-iface-info", &data, &ret),
                      exit, ERROR, "set-cell-iface-info failed");

    when_failed_trace(set_netdev_if_enabled(cell_iface->netdev_intf, enable), exit, ERROR, "set_netdev_if_enabled failed");

    rv = 0;

exit:
    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    return rv;
}
