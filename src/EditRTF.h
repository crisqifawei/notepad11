// encoding: UTF-8
/******************************************************************************
*                                                                             *
*                                                                             *
* Notepad11                                                                    *
*                                                                             *
* EditRTF.h                                                                   *
*   Copy current selection (or whole document) to clipboard as RTF,           *
*   preserving Scintilla syntax highlighting.                                 *
*   Based on Notepad4's SaveToStreamRTF (in turn based on SciTE's             *
*   ExportRTF.cxx).                                                           *
*                                                                             *
*                                                  (c) Notepad11 2008-2026   *
*                                                    https://notepad11.com   *
*                                                                             *
*                                                                             *
*******************************************************************************/
#pragma once
#ifndef _NP11_EDIT_RTF_H_
#define _NP11_EDIT_RTF_H_

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Copy current selection as RTF + UTF-16 plain text to clipboard.
// If selection is empty, falls back to the whole document.
// No-op on empty document.
void EditCopyAsRTF(HWND hwnd);

#ifdef __cplusplus
}
#endif

#endif // _NP11_EDIT_RTF_H_
