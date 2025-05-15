#include <stdio.h>
#include <ada_hal>

static const char *TAG = "example";

void __gnat_last_chance_handler(void)
{
    while (1){
        ESP_LOGI(TAG, "__gnat_last_chance_handler\n");
        continue;
    }
}

void app_main(void)
{
    /* Call Ada elaboration code */
    
    Ada_Codeinit();
    
    /* ------------------------- */

    while (1)
    {
        ada_code_exec();
    }

}
