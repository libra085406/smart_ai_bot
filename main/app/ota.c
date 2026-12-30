#include "ota.h"
#include "bsp.h"
#include "bsp_config.h"

#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "esp_tls.h"
#include <sys/param.h>
#include <stdlib.h>

#define TAG "ota"

static char *output_buffer = NULL;
static int output_len = 0;
static int current_len = 0;

#define MAX_HTTP_OUTPUT_BUFFER 2048

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    // Stores number of bytes read
    switch (evt->event_id)
    {
    case HTTP_EVENT_ERROR:
        ESP_LOGD(TAG, "HTTP_EVENT_ERROR");
        break;
    case HTTP_EVENT_ON_CONNECTED:
        ESP_LOGD(TAG, "HTTP_EVENT_ON_CONNECTED");
        break;
    case HTTP_EVENT_HEADER_SENT:
        ESP_LOGD(TAG, "HTTP_EVENT_HEADER_SENT");
        break;
    case HTTP_EVENT_ON_HEADER:
        ESP_LOGD(TAG, "HTTP_EVENT_ON_HEADER, key=%s, value=%s", evt->header_key, evt->header_value);
        if (strcmp(evt->header_key, "Content-Length") == 0)
        {
            output_len = atoi(evt->header_value);
            output_buffer = (char *)calloc(output_len + 1, sizeof(char));
        }
        break;
    case HTTP_EVENT_ON_HEADERS_COMPLETE:
        ESP_LOGD(TAG, "HTTP_EVENT_ON_HEADERS_COMPLETE");
        break;
    case HTTP_EVENT_ON_DATA:
        ESP_LOGD(TAG, "HTTP_EVENT_ON_DATA, len=%d", evt->data_len);
        memcpy(output_buffer + current_len, evt->data, evt->data_len);
        current_len += evt->data_len;

        break;
    case HTTP_EVENT_ON_FINISH:
        ESP_LOGD(TAG, "HTTP_EVENT_ON_FINISH");
        ESP_LOGW(TAG, "Response: %s", output_buffer);
        if (output_buffer != NULL)
        {
            free(output_buffer);
            output_buffer = NULL;
        }
        output_len = 0;
        break;
    case HTTP_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "HTTP_EVENT_DISCONNECTED");
        int mbedtls_err = 0;
        esp_err_t err = esp_tls_get_and_clear_last_error((esp_tls_error_handle_t)evt->data, &mbedtls_err, NULL);
        if (err != 0)
        {
            ESP_LOGI(TAG, "Last esp error code: 0x%x", err);
            ESP_LOGI(TAG, "Last mbedtls failure: 0x%x", mbedtls_err);
        }
        if (output_buffer != NULL)
        {
            free(output_buffer);
            output_buffer = NULL;
        }
        output_len = 0;
        break;
    case HTTP_EVENT_REDIRECT:
        ESP_LOGD(TAG, "HTTP_EVENT_REDIRECT");
        esp_http_client_set_header(evt->client, "From", "user@example.com");
        esp_http_client_set_header(evt->client, "Accept", "text/html");
        esp_http_client_set_redirection(evt->client);
        break;
    default:
        break;
    }
    return ESP_OK;
}

esp_err_t ota_check_version(ota_result_t *result)
{
    if (!result)
        return ESP_ERR_INVALID_ARG;
    memset(result, 0, sizeof(ota_result_t));

    // 1. 准备动态缓冲区接收响应（通过 user_data 传给回调，不用全局变量）
    // dyn_buffer_t resp_buf;
    // dyn_buffer_init(&resp_buf, 1024);

    esp_http_client_config_t config = {
        .host = OTA_SERVER_HOST,
        .path = OTA_SERVER_PATH,
        .transport_type = HTTP_TRANSPORT_OVER_SSL,
        .event_handler = http_event_handler,
        // .user_data = &resp_buf,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 5000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "User-Agent", APP_USER_AGENT);
    esp_http_client_set_header(client, "Device-Id", bsp_get_mac());
    esp_http_client_set_header(client, "Client-Id", bsp_get_uuid());

    // 2. 向 bsp 要一份打包好的上报 JSON
    char *post_body = bsp_build_system_info_json();
    esp_http_client_set_post_field(client, post_body, strlen(post_body));

    // 3. 发请求并解析响应
    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK && esp_http_client_get_status_code(client) == 200)
    {
        // err = ota_parse_response(resp_buf.data, result);
    }

    // 4. 统一清理
    free(post_body);
    // dyn_buffer_free(&resp_buf);
    esp_http_client_cleanup(client);
    return err;
}