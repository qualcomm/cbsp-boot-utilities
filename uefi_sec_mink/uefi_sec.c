/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <unistd.h>

#include <MinkCom.h>
#include <IClientEnv.h>
#include <IUEFISecApp.h>

#define TABLE_ID_RESERVED 0
#define UEFISECAPP_UID 0x19D
#define SYNC_INTERVAL_SECONDS 600

static Object root_env = Object_NULL;
static Object client_env = Object_NULL;
static Object uefisec_app = Object_NULL;

static int start_mink_client(void)
{
	int32_t result;
	int32_t ret;

	result = MinkCom_getRootEnvObject(&root_env);
	if (result != Object_OK || Object_isNull(root_env)) {
		syslog(LOG_ERR, "MinkCom_getRootEnvObject failed: result=%d (0x%x)",
		       result, (uint32_t)result);
		return -1;
	}

	result = MinkCom_getClientEnvObject(root_env, &client_env);
	if (result != Object_OK || Object_isNull(client_env)) {
		syslog(LOG_ERR, "MinkCom_getClientEnvObject failed: result=%d (0x%x)",
		       result, (uint32_t)result);
		return -1;
	}
	syslog(LOG_NOTICE, "MinkCom_getClientEnvObject succeeded: object_returned=yes");

	syslog(LOG_NOTICE, "IClientEnv_open request: uid=%u (0x%x)",
	       UEFISECAPP_UID, UEFISECAPP_UID);
	ret = IClientEnv_open(client_env, UEFISECAPP_UID, &uefisec_app);
	syslog(LOG_NOTICE,
	       "IClientEnv_open returned: uid=%u (0x%x) result=%d (0x%x) object_returned=%s",
	       UEFISECAPP_UID, UEFISECAPP_UID, ret, (uint32_t)ret,
	       Object_isNull(uefisec_app) ? "no" : "yes");
	if (ret != Object_OK || Object_isNull(uefisec_app)) {
		syslog(LOG_ERR,
		       "opening UEFISecApp UID %u (0x%x) failed: result=%d (0x%x)",
		       UEFISECAPP_UID, UEFISECAPP_UID, ret, (uint32_t)ret);
		return -1;
	}

	syslog(LOG_NOTICE, "opened UEFISecApp UID %u (0x%x) successfully",
	       UEFISECAPP_UID, UEFISECAPP_UID);
	return 0;
}

static int sync_variable_tables(void)
{
	uint32_t table_id = TABLE_ID_RESERVED;
	uint32_t error_code = 0;
	int32_t result;

	result = IUEFISecApp_syncVarTables(uefisec_app, table_id, &error_code);
	if (result != Object_OK) {
		syslog(LOG_ERR, "syncVarTables transport failed: result=%d (0x%x)",
		       result, (uint32_t)result);
		return -1;
	}
	if (error_code != 0) {
		syslog(LOG_ERR, "syncVarTables returned error 0x%x", error_code);
		return -1;
	}

	syslog(LOG_NOTICE, "syncVarTables completed successfully");
	return 0;
}

static void stop_mink_client(void)
{
	Object_RELEASE_IF(uefisec_app);
	uefisec_app = Object_NULL;
	Object_RELEASE_IF(client_env);
	client_env = Object_NULL;
	Object_RELEASE_IF(root_env);
	root_env = Object_NULL;
}

int main(int argc, char *argv[])
{
	int one_shot = argc == 2 && atoi(argv[1]) == 1;
	int ret = EXIT_SUCCESS;

	openlog("uefi_sec", LOG_PID | (isatty(STDERR_FILENO) ? LOG_PERROR : 0), LOG_DAEMON);
	if (start_mink_client() != 0) {
		ret = EXIT_FAILURE;
		goto out;
	}

	do {
		if (sync_variable_tables() != 0)
			ret = EXIT_FAILURE;
		if (one_shot)
			break;
		sleep(SYNC_INTERVAL_SECONDS);
	} while (1);

out:
	stop_mink_client();
	closelog();
	return ret;
}
