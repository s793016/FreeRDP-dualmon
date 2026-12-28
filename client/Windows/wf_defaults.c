/**
 * FreeRDP: A Remote Desktop Protocol Implementation
 *
 * Copyright 2022 Stefan Koell
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <windows.h>
#include <wincred.h>
#include <stdio.h>
#include <malloc.h>
#include <freerdp/settings.h>

#include "wf_defaults.h"

static PCWSTR ValidateString(const BYTE* pb, ULONG cb)
{
	if (!pb || !cb)
		return 0;

	if (cb % sizeof(WCHAR) != 0)
		return 0;

	return (PCWSTR)pb;
}

/* marks the credentials written by SaveServerCredentials */
static WCHAR CredentialComment[] = L"Saved by wfreerdp";

static PWSTR ServerTargetName(rdpSettings* settings)
{
	char target[512] = WINPR_C_ARRAY_INIT;
	PCSTR host = freerdp_settings_get_string(settings, FreeRDP_ServerHostname);

	if (!host || (_snprintf(target, sizeof(target) - 1, "TERMSRV/%s", host) < 0))
		return nullptr;
	return ConvertUtf8ToWCharAlloc(target, nullptr);
}

BOOL SaveServerCredentials(rdpSettings* settings)
{
	BOOL rc = FALSE;
	char full[CREDUI_MAX_USERNAME_LENGTH + 1] = WINPR_C_ARRAY_INIT;
	PCSTR user = freerdp_settings_get_string(settings, FreeRDP_Username);
	PCSTR domain = freerdp_settings_get_string(settings, FreeRDP_Domain);
	PCSTR password = freerdp_settings_get_string(settings, FreeRDP_Password);

	if (!user || !password || !*user || !*password)
		return FALSE;
	const int len = (domain && *domain)
	                    ? _snprintf(full, sizeof(full) - 1, "%s\\%s", domain, user)
	                    : _snprintf(full, sizeof(full) - 1, "%s", user);
	if (len < 0)
		return FALSE;

	size_t cch = 0;
	PWSTR target = ServerTargetName(settings);
	PWSTR userW = ConvertUtf8ToWCharAlloc(full, nullptr);
	PWSTR passwordW = ConvertUtf8ToWCharAlloc(password, &cch);
	if (target && userW && passwordW)
	{
		CREDENTIALW cred = WINPR_C_ARRAY_INIT;
		cred.Type = CRED_TYPE_GENERIC;
		cred.TargetName = target;
		cred.UserName = userW;
		cred.Comment = CredentialComment;
		cred.CredentialBlob = (LPBYTE)passwordW;
		cred.CredentialBlobSize = (DWORD)(cch * sizeof(WCHAR));
		cred.Persist = CRED_PERSIST_LOCAL_MACHINE;
		rc = CredWriteW(&cred, 0);
	}
	if (passwordW)
		SecureZeroMemory(passwordW, cch * sizeof(WCHAR));
	free(passwordW);
	free(userW);
	free(target);
	return rc;
}

BOOL DeleteServerCredentials(rdpSettings* settings)
{
	BOOL rc = FALSE;
	PCREDENTIALW cred = nullptr;
	PWSTR target = ServerTargetName(settings);

	/* leave credentials alone that something else stored */
	if (target && CredReadW(target, CRED_TYPE_GENERIC, 0, &cred))
	{
		if (cred->Comment && (wcscmp(cred->Comment, CredentialComment) == 0))
			rc = CredDeleteW(target, CRED_TYPE_GENERIC, 0);
		CredFree(cred);
	}
	free(target);
	return rc;
}

static void AddDefaultSettings_I(rdpSettings* settings, size_t idHostname, size_t idUsername,
                                 size_t idDomain, size_t idPassword)
{
	static const PSTR TERMSRV = "TERMSRV/%s";

	PSTR TargetName = nullptr;
	PSTR UserName = nullptr;
	PWSTR TargetNameW = nullptr;
	PWSTR ServerHostNameW = nullptr;
	PWSTR ParsedUserNameW = nullptr;
	PWSTR ParsedDomainW = nullptr;
	PWSTR PasswordNullTerminatedW = nullptr;
	PCREDENTIALW Credential = WINPR_C_ARRAY_INIT;

	PCSTR ServerHostname = freerdp_settings_get_string(settings, idHostname);

	if (!ServerHostname)
		return;

	BOOL bExistUserName = freerdp_settings_get_string(settings, idUsername) != 0;
	BOOL bExistPassword = freerdp_settings_get_string(settings, idPassword) != 0;

	if (bExistUserName && bExistPassword)
		return;

	int len = _snprintf(TargetName, 0, TERMSRV, ServerHostname);
	if (len < 0)
		goto fail;

	len++;
	TargetName = (PSTR)malloc(len);

	if (!TargetName)
		goto fail;

	const int rlen = _snprintf(TargetName, len, TERMSRV, ServerHostname);
	if (rlen < 0)
		goto fail;

	TargetName[len - 1] = 0;

	TargetNameW = ConvertUtf8ToWCharAlloc(TargetName, nullptr);
	if (!TargetNameW)
		goto fail;

	if (!CredReadW(TargetNameW, CRED_TYPE_GENERIC, 0, &Credential))
		goto fail;

	/* a password stored for one account must not be sent for another */
	if (bExistUserName && Credential->UserName)
	{
		PCSTR user = freerdp_settings_get_string(settings, idUsername);
		const WCHAR* stored = wcsrchr(Credential->UserName, L'\\');
		stored = stored ? stored + 1 : Credential->UserName;
		PWSTR userW = ConvertUtf8ToWCharAlloc(user, nullptr);
		const BOOL same = userW && (_wcsicmp(userW, stored) == 0);
		free(userW);
		if (!same)
			goto fail;
	}

	if (!bExistPassword)
	{
		const WCHAR* PasswordW =
		    ValidateString(Credential->CredentialBlob, Credential->CredentialBlobSize);

		PasswordNullTerminatedW = (PWSTR)calloc(Credential->CredentialBlobSize + 1, sizeof(WCHAR));

		if (!PasswordNullTerminatedW)
			goto fail;

		/* CredentialBlobSize is in bytes */
		if (PasswordW)
			memcpy(PasswordNullTerminatedW, PasswordW, Credential->CredentialBlobSize);

		if (PasswordNullTerminatedW)
		{
			if (!freerdp_settings_set_string_from_utf16(settings, idPassword,
			                                            PasswordNullTerminatedW))
			{
				goto fail;
			}
		}
	}

	if (!bExistUserName)
	{
		const WCHAR* UserNameW = Credential->UserName;

		if (UserNameW)
		{
			ParsedUserNameW = calloc(CREDUI_MAX_USERNAME_LENGTH + 1, sizeof(WCHAR));
			if (!ParsedUserNameW)
				goto fail;

			ParsedDomainW = calloc(CREDUI_MAX_DOMAIN_TARGET_LENGTH + 1, sizeof(WCHAR));
			if (!ParsedDomainW)
				goto fail;

			DWORD ParseResult =
			    CredUIParseUserNameW(UserNameW, ParsedUserNameW, CREDUI_MAX_USERNAME_LENGTH + 1,
			                         ParsedDomainW, CREDUI_MAX_DOMAIN_TARGET_LENGTH + 1);

			if (ParseResult == NO_ERROR)
			{
				if (!freerdp_settings_set_string_from_utf16(settings, idUsername, ParsedUserNameW))
					goto fail;

				if (*ParsedDomainW != 0)
				{
					if (!freerdp_settings_set_string_from_utf16(settings, idDomain, ParsedDomainW))
						goto fail;
				}
			}
			else if (ParseResult == ERROR_INVALID_ACCOUNT_NAME)
			{
				if (!freerdp_settings_set_string_from_utf16(settings, idUsername, UserNameW))
					goto fail;
			}
		}
	}

fail:
	if (Credential)
	{
		CredFree(Credential);
	}
	free(TargetName);
	free(UserName);
	free(TargetNameW);
	free(ServerHostNameW);
	free(ParsedUserNameW);
	free(ParsedDomainW);
	free(PasswordNullTerminatedW);
	return;
}

void WINAPI AddDefaultSettings(rdpSettings* settings)
{
	AddDefaultSettings_I(settings, FreeRDP_ServerHostname, FreeRDP_Username, FreeRDP_Domain,
	                     FreeRDP_Password);
	AddDefaultSettings_I(settings, FreeRDP_GatewayHostname, FreeRDP_GatewayUsername,
	                     FreeRDP_GatewayDomain, FreeRDP_GatewayPassword);
}
