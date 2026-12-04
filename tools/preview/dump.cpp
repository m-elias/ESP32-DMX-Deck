// Writes the firmware's web pages to files so they can be previewed in a browser.
#include <cstdio>
#include <string>
#ifndef FW_VERSION
#define FW_VERSION "preview"
#endif
#include "web_styles.h"
#include "web_pages.h"
static void put(const char *name, const char *s) {
  std::string path = std::string("out/") + name;
  FILE *f = fopen(path.c_str(), "w"); fputs(s, f); fclose(f);
}
int main() {
  put("touch.css", TOUCH_CSS); put("faders.js", FADERS_JS); put("restore.js", RESTORE_JS);
  put("home.html", HOME_PAGE); put("network.html", NETWORK_PAGE); put("firmware.html", FIRMWARE_PAGE);
  put("setup.html", SETUP_PAGE); put("login.html", LOGIN_PAGE); put("users.html", USERS_PAGE);
  put("dmx.html", DMX_PAGE); put("settings.html", SETTINGS_PAGE); put("scenes.html", SCENES_PAGE);
}
