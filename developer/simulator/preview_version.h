#pragma once
/* Application release, independent of the camera firmware version. */
#define NOVA_MAJOR 0
#define NOVA_MINOR 90
#define NOVA_PATCH 8
#define NOVA_CHANNEL "Preview"
#define NOVA_STR_IMPL(x) #x
#define NOVA_STR(x) NOVA_STR_IMPL(x)
#define NOVA_VERSION "v" NOVA_STR(NOVA_MAJOR) "." NOVA_STR(NOVA_MINOR) NOVA_STR(NOVA_PATCH) " " NOVA_CHANNEL
#define NOVA_VERSION_CODE ((NOVA_MAJOR << 16) | (NOVA_MINOR << 8) | NOVA_PATCH)
