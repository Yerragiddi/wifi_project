#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include <esp_http_server.h>
#include "driver/gpio.h"

// Define the pin we want to use (Pin 2 is usually the onboard LED)
#define LED_PIN 2
#define BUZZER_PIN 4
// Define your phone's hotspot credentials here
#define ESP_WIFI_SSID      "your_ssid"//replace these with your actual credentials
#define ESP_WIFI_PASS      "your_password"
#define MAXIMUM_RETRY      5

// A tag for our terminal logs
static const char *TAG = "WIFI_PROJECT";

// Global variable to keep track of retries
static int s_retry_num = 0;

// Global State to remember if the LED is on or off
static int led_state = 0;
static int buzzer_state = 0;
static void event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    // EVENT 1: The Wi-Fi radio is powered on and ready. Let's tell it to connect.
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
        ESP_LOGI(TAG, "Radio started. Attempting to connect...");
    } 
    
    // EVENT 2: The connection dropped or the password was wrong.
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < MAXIMUM_RETRY) {
            esp_wifi_connect(); // The Retry Logic!
            s_retry_num++;
            ESP_LOGI(TAG, "Connection failed. Retrying... (%d/%d)", s_retry_num, MAXIMUM_RETRY);
        } else {
            ESP_LOGE(TAG, "Failed to connect to the hotspot after maximum retries.");
        }
    } 
    
    // EVENT 3: Success! The router (your phone) gave us an IP address.
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "SUCCESS! Got IP Address: " IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0; // Reset the counter for future disconnects
    }
}

// 1. The Upgraded HTML (Now with a tiny Javascript 'fetch' command on the button)
const char* html_page = "<html><body><h1>Manohar's ESP32 Server</h1>"
                        "<button onclick=\"fetch('/toggle', {method: 'POST'})\">Toggle LED</button>"
                        "<button onclick=\"fetch('/buzzer', {method: 'POST'})\">RING BUZZER</button>"
                        "</body></html>";
// 2. The Handler for GET (What happens when a phone visits the IP)
esp_err_t root_get_handler(httpd_req_t *req) {
    httpd_resp_send(req, html_page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// 3. The Menu Link for the GET Action (This was missing!)
httpd_uri_t root_uri = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = root_get_handler,
    .user_ctx  = NULL
};

// 4. The Action (What happens when the button is clicked)
esp_err_t led_post_handler(httpd_req_t *req) {
    led_state = !led_state; // Flip the state (0 becomes 1, 1 becomes 0)
    gpio_set_level(LED_PIN, led_state); // Send the voltage to the actual physical pin!
    
    ESP_LOGI(TAG, "BAM! Button clicked. LED state is now %d", led_state);
    
    // Tell the browser "Message received successfully" so it doesn't hang
    httpd_resp_send(req, "OK", HTTPD_RESP_USE_STRLEN); 
    return ESP_OK;
}

// 5. The Menu Link for the Toggle Action (Must come AFTER led_post_handler)
httpd_uri_t toggle_uri = {
    .uri       = "/toggle",
    .method    = HTTP_POST,
    .handler   = led_post_handler,
    .user_ctx  = NULL
};
//the buzzer sound
esp_err_t buzzer_post_handler(httpd_req_t *req){
  buzzer_state = !buzzer_state;
gpio_set_level(BUZZER_PIN, buzzer_state);

ESP_LOGI(TAG, "yo buzzer might be ringing right?");

httpd_resp_send(req, "OK", HTTPD_RESP_USE_STRLEN);
return ESP_OK;}
//the menu link for  the buzzer action
httpd_uri_t buzzer_uri = {
    .uri   = "/buzzer",
    .method = HTTP_POST,
    .handler = buzzer_post_handler,
    .user_ctx = NULL
};
// 6. The Star}ter Engine (Boots the server and registers the menu links)
httpd_handle_t start_webserver(void) {
    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG(); // Use default port 80

    ESP_LOGI(TAG, "Starting web server...");
    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_register_uri_handler(server, &root_uri);
        httpd_register_uri_handler(server, &toggle_uri);
       httpd_register_uri_handler(server, &buzzer_uri);
        return server;
    }
    ESP_LOGE(TAG, "Failed to start server!");
    return NULL;
}

void app_main(void)
{
    // Initialize the physical led pin
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

   gpio_reset_pin(BUZZER_PIN);
  gpio_set_direction(BUZZER_PIN, GPIO_MODE_OUTPUT);
    // 1. Initialize NVS (Non-Volatile Storage)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "Starting Wi-Fi Setup...");

    // 2. Initialize the LwIP core network stack
    ESP_ERROR_CHECK(esp_netif_init());

    // 3. Create the default Event Loop
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    
    // Create a default network interface for the Station
    esp_netif_create_default_wifi_sta();

    // 4. Initialize Wi-Fi with default configs
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // 5. Register our Event Handler to listen to WIFI and IP events
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, NULL));

    // 6. Configure our SSID and Password
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = ESP_WIFI_SSID,
            .password = ESP_WIFI_PASS,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK, // Minimum security required
        },
    };

    // 7. Set mode to Station, apply config, and START!
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Wi-Fi initialization phase complete. Waiting for events...");

    // Start the web server!
    start_webserver();
}
