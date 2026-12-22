#pragma once
#include "pixels.hpp"
#include "bsp/esp_mosaico.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_io.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

namespace board {
static_assert(BSP_LCD_H_RES == width && BSP_LCD_V_RES == height && BSP_LCD_BITS_PER_PIXEL == 16);
class Display {
    esp_lcd_panel_handle_t panel = nullptr;
    esp_lcd_panel_io_handle_t io = nullptr;
    SemaphoreHandle_t submitted = nullptr, complete = nullptr;
    uint16_t *dma[2]{}, *pages[2]{};
    int writing = 0;
    Update update;
    bool ok = false;
    bool transfer(){
        int sent=0;
        for(int i=0;i<stripes;i++){
            if(!update.dirty[i])continue;
            auto* dst=dma[sent&1];
            toWire(dst,update.source+chunk*i);
            // The CO5300 issues CASET/RASET before each stripe. In this IDF
            // the first tx_param synchronously retires the previous DMA job.
            // Keep the next stripe in the other buffer until that happens.
            esp_err_t e=esp_lcd_panel_draw_bitmap(panel,0,i*rows,width,(i+1)*rows,dst);
            if(e!=ESP_OK){
                ESP_LOGE("rainspire","Panel stripe %d: %s",i,esp_err_to_name(e));
                return false;
            }
            ++sent;
        }
        if(!sent)return true;
        esp_err_t e=esp_lcd_panel_io_tx_param(io,-1,nullptr,0);
        if(e!=ESP_OK)ESP_LOGE("rainspire","Panel drain: %s",esp_err_to_name(e));
        return e==ESP_OK;
    }
    void run(){
        // SPI routing and all transactions belong to this CPU. In particular
        // no ISR on the render core races a completion semaphore on this one.
        auto e=bsp_display_new(nullptr,&panel);
        ok=e==ESP_OK&&panel&&(io=bsp_display_get_panel_io());
        if(!ok)ESP_LOGE("rainspire","Panel startup: %s",esp_err_to_name(e));
        xSemaphoreGive(complete);
        bool first=true;
        while(ok){
            xSemaphoreTake(submitted,portMAX_DELAY);
            ok=transfer();
            if(ok&&first){
                ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_display_brightness_set(68));
                first=false;
            }
            xSemaphoreGive(complete);
        }
        vTaskDelete(nullptr);
    }
    bool waitScan(){
        int waits=0;
        while(xSemaphoreTake(complete,pdMS_TO_TICKS(800))!=pdTRUE){
            ESP_LOGW("rainspire","Waiting for panel transfer %d",++waits);
            if(waits>=6)return false;
        }
        return ok;
    }
public:
    bool start(){
        submitted=xSemaphoreCreateBinary();complete=xSemaphoreCreateBinary();
        if(!submitted||!complete)return false;
        for(auto &buf:dma){
            buf=static_cast<uint16_t*>(heap_caps_aligned_alloc(64,chunk*2,MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA));
            if(!buf)return false;
        }
        for(auto &buf:pages){
            buf=static_cast<uint16_t*>(heap_caps_calloc(width*height,2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
            if(!buf)return false;
        }
        if(xTaskCreatePinnedToCore([](void* p){static_cast<Display*>(p)->run();},
            "rain_lcd",7168,this,6,nullptr,0)!=pdPASS||!waitScan())return false;
        xSemaphoreGive(complete);return true;
    }
    uint16_t* page(){return pages[writing];}
    bool show(bool first){
        if(!waitScan())return false;
        update.select(page());writing^=1;xSemaphoreGive(submitted);
        if(first){if(!waitScan())return false;xSemaphoreGive(complete);}
        return true;
    }
};
} // namespace board
