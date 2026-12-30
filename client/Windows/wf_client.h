/**
 * FreeRDP: A Remote Desktop Protocol Implementation
 * Windows Client
 *
 * Copyright 2009-2011 Jay Sorg
 * Copyright 2010-2011 Vic Lee
 * Copyright 2010-2011 Marc-Andre Moreau <marcandre.moreau@gmail.com>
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

#ifndef FREERDP_CLIENT_WIN_INTERFACE_H
#define FREERDP_CLIENT_WIN_INTERFACE_H

#include <winpr/windows.h>

#include <winpr/collections.h>

#ifdef WITH_PROGRESS_BAR
#include <shobjidl.h>
#endif

#include <freerdp/api.h>
#include <freerdp/freerdp.h>
#include <freerdp/gdi/gdi.h>
#include <freerdp/gdi/dc.h>
#include <freerdp/gdi/region.h>
#include <freerdp/codec/color.h>

#include <freerdp/client/rail.h>
#include <freerdp/channels/channels.h>
#include <freerdp/codec/rfx.h>
#include <freerdp/codec/nsc.h>
#include <freerdp/client/file.h>

#include "wf_channels.h"
#include "wf_floatbar.h"
#include "wf_event.h"
#include "wf_cliprdr.h"

#ifdef __cplusplus
extern "C"
{
#endif

// System menu constants
#define SYSCOMMAND_ID_SMARTSIZING 1000
#define SYSCOMMAND_ID_REQUEST_CONTROL 1001
/* dualmon: ids 1011..1013, view = id - 1010 */
#define SYSCOMMAND_ID_DUALMON_BASE 1010
#define SYSCOMMAND_ID_DUALMON_SCALE 1014
#define WM_FREERDP_DUALMON_VIEW (WM_USER + 101)

#define DUALMON_VIEW_LEFT 1
#define DUALMON_VIEW_RIGHT 2
#define DUALMON_VIEW_BOTH 3

	typedef struct
	{
		rdpBitmap _bitmap;
		HDC hdc;
		HBITMAP bitmap;
		HBITMAP org_bitmap;
		BYTE* pdata;
	} wfBitmap;

	typedef struct
	{
		rdpPointer pointer;
		HCURSOR cursor;
	} wfPointer;

	struct wf_context
	{
		rdpClientContext common;

		int offset_x;
		int offset_y;
		int fullscreen_toggle;
		int fullscreen;
		int percentscreen;
		WCHAR* window_title;
		int client_x;
		int client_y;
		int client_width;
		int client_height;

		HANDLE keyboardThread;

		HICON icon;
		HWND hWndParent;
		HINSTANCE hInstance;
		WNDCLASSEX wndClass;
		LPCTSTR wndClassName;
		HCURSOR hDefaultCursor;

		UINT systemMenuInsertPosition;

		HWND hwnd;
		BOOL is_shown;
		ITaskbarList3* taskBarList;
		POINT diff;

		wfBitmap* primary;
		wfBitmap* drawing;
		HCURSOR cursor;
		HBRUSH brush;
		HBRUSH org_brush;
		RECT update_rect;
		RECT scale_update_rect;

		DWORD mainThreadId;
		DWORD keyboardThreadId;

		rdpFile* connectionRdpFile;

		BOOL disablewindowtracking;

		BOOL updating_scrollbars;
		BOOL xScrollVisible;
		int xMinScroll;
		int xCurrentScroll;
		int xMaxScroll;

		BOOL yScrollVisible;
		int yMinScroll;
		int yCurrentScroll;
		int yMaxScroll;

		void* clipboard;
		CliprdrClientContext* cliprdr;

		wfFloatBar* floatbar;

		RailClientContext* rail;
		wHashTable* railWindows;
		BOOL isConsole;

		DispClientContext* disp;
		/* dualmon: report two fixed monitors to the server, show one (or both) locally */
		BOOL dualmon;
		int dualmon_w; /* size of each remote monitor */
		int dualmon_h;
		int dualmon_view; /* DUALMON_VIEW_* */
		BOOL dualmon_scale; /* windowed: scale to fit instead of cropping with scroll bars */

		BOOL credentials_stored; /* the password came from the Windows credential store */
		BOOL credentials_save;   /* store it once the connection is up */

		UINT64 lastSentDate;
		BOOL wasMaximized;
	};

	/**
	 * Client Interface
	 */

	FREERDP_API int RdpClientEntry(RDP_CLIENT_ENTRY_POINTS* pEntryPoints);
	FREERDP_API BOOL wf_dualmon_enable(wfContext* wfc, int width, int height);
	BOOL wf_dualmon_transform(wfContext* wfc, RECT* src, RECT* dst);
	void wf_dualmon_set_view(wfContext* wfc, int view);
	void wf_dualmon_set_scale(wfContext* wfc, BOOL scale);

	FREERDP_API int freerdp_client_set_window_size(wfContext* wfc, int width, int height);
	FREERDP_API void wf_size_scrollbars(wfContext* wfc, UINT32 client_width, UINT32 client_height);

#ifdef __cplusplus
}
#endif

#endif /* FREERDP_CLIENT_WIN_INTERFACE_H */
