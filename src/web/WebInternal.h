#pragma once

// WheelStat - declarations shared by the web source files. Internal to
// src/web: the rest of the firmware only includes Web.h.

#include <Arduino.h>
#include <WebServer.h>

#include "PageWriter.h"

namespace web {

extern WebServer server;

constexpr char CONTENT_HTML[] = "text/html; charset=utf-8";
constexpr char CONTENT_TEXT[] = "text/plain; charset=utf-8";

enum class Tab : uint8_t { Sessions, Live, Tracks, Compare, Settings };

// --- Shared helpers (Web.cpp) ----------------------------------------------
// Document head plus the brand/navigation bar common to every page, with
// the current tab highlighted.
void beginPage(Print &page, const char *title, Tab activeTab);
void endPage(Print &page);

// Prints text coming from the user or from files with the HTML special
// characters escaped.
void printEscaped(Print &out, const char *text);

// A track name as stored in a log, with the free-mode token localised.
void printTrackName(Print &out, const char *name);

// A button that changes something on the device: a small POST form, since
// such actions are never plain links (see Web.cpp). `field`/`value` is the
// one parameter it sends, or null; `confirmText`, if not null, is asked
// first. The class "link" makes it look like the links around it.
void postButton(Print &page, const char *action, const char *field, const char *value,
                const char *cssClass, const char *label, const char *confirmText = nullptr);

// Session start times. The device knows only UTC, which is what
// printUtcText() writes ("2026-12-07 14:32 UTC"); printLocalTime() wraps it
// in an element that printLocalTimeScript(), once at the end of the page,
// rewrites in the phone's own time zone.
void printUtcText(Print &page, uint32_t unixSeconds);
void printLocalTime(Print &page, uint32_t unixSeconds);
void printLocalTimeScript(Print &page);

// 303 redirect: after an action the page reloads already up to date.
void redirect(const char *location);

// Everything that touches the files is refused while recording: streaming a
// large file would stall the loop (and the telemetry) for seconds. Sends the
// error and returns true if a recording is in progress.
bool rejectWhileRecording();

// Resolves the "f" argument into the path of an existing session log. On
// failure it has already answered 404.
bool requestedLog(char *path, size_t size);

// --- Handlers ---------------------------------------------------------------
void handleStyle();            // WebAssets.cpp
void handleLive();

void handleSessions();         // WebPages.cpp
void handleTracks();
void handleCompare();

void handleSessionView();      // WebSession.cpp

void handleSettings();         // WebSettings.cpp
void handleSettingsSave();
void handleSettingsReset();
void handleUpdateUpload();
void handleUpdateDone();

void handleData();             // WebActions.cpp
void handleSessionData();
void handleDownload();
void handleGpx();
void handleDelete();
void handleRecordsReset();
void handleTrackCreate();
void handleTrackSelect();
void handleTrackFree();
void handleTrackDelete();
void handleCheckpointAdd();
void handleCheckpointsClear();

// Set by web::onFirmwareUpload().
extern void (*firmwareUploadCallback)();

}  // namespace web
