#include "esp_vfs.h"
#include "esp_vfs_fat.h"
#include "esp_log.h"

const char* BaseUrl = "/spiflash";

void fatfsInit()
{
    ESP_LOGI(__func__, "fatfs_init");
    const esp_vfs_fat_mount_config_t MountConfig = {
        .allocation_unit_size = 4096,
        .disk_status_check_enable = true,
        .format_if_mount_failed = false,
        .max_files = 1,
        .use_one_fat = false,
    };
    static wl_handle_t WlHandle = WL_INVALID_HANDLE;
    ESP_ERROR_CHECK(esp_vfs_fat_spiflash_mount_ro(BaseUrl, "storage", &MountConfig));
}


