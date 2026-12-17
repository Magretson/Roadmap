#ifndef ROADMAP_APPLICATION_H
#define ROADMAP_APPLICATION_H

// Keep APP_ID a single filename-safe identifier. Both build scripts read it.
#define APP_ID Roadmap
#define APP_VERSION L"0.1.1"

#define APP_STRING_INNER(x) #x
#define APP_STRING(x) APP_STRING_INNER(x)
#define APP_WIDE_INNER(x) L##x
#define APP_WIDE(x) APP_WIDE_INNER(x)
#define APP_NAME APP_WIDE(APP_STRING(APP_ID))
#define APP_TITLE APP_NAME L"  /  " APP_VERSION
#define APP_CLASS APP_NAME L"MainWindow"
#define APP_BADGE L"P O R T A B L E    /    V " APP_VERSION

#define APP_MIN_W 480
#define APP_MIN_H 340
#define APP_DEFAULT_W 1120
#define APP_DEFAULT_H 740
#define APP_TITLE_FONT L"Georgia"
#define APP_UI_FONT L"Segoe UI"
#define APP_OPEN_LABEL L"Open Worlds folder"
#define APP_ENTER_LABEL L"Fullscreen   F11"
#define APP_EXIT_LABEL L"Exit fullscreen   Esc"

// Windows COLORREF values are written as 0xBBGGRR.
#define INK 0x29251a
#define GOLD 0x84c9ed
#define LIGHT 0xe3f0f6
#define MUTED 0xbec3ac

// Portable paths relative to the running executable.
#define APP_WORLDS L"Worlds"
#define APP_CONFIG L"Config"
#define APP_LOGS L"Logs"
#define APP_SETTINGS APP_CONFIG L"\\Window.ini"
#define APP_LOGFILE APP_LOGS L"\\Errors.log"
#define APP_SECTION L"Window"
#endif
