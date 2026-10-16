
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/select.h>
#include <ctype.h>

#define PORT 5683

#define SERVER_STOP      0
#define SERVER_START     1
#define SERVER_SHUTDOWN  2


/* =========================================
   COAP OPTION
   ========================================= */

typedef struct
{
    uint8_t options_delta : 4;
    uint8_t options_length : 4;
    char options_value[15];

} CoAP_Options;


/* =========================================
   COAP PAYLOAD
   ========================================= */

typedef struct
{
    uint32_t payload;
    uint16_t payload_length;

} CoAP_Payload;


/* =========================================
   COAP MESSAGE
   ========================================= */

typedef struct
{
    uint8_t version : 2;
    uint8_t type : 2;
    uint8_t token_length : 4;

    uint8_t code;
    uint16_t message_id;
    uint8_t token;

    CoAP_Options option[2];

    uint8_t payload_marker;

    CoAP_Payload payload;

} CoAP_Message;


/* =========================================
   SENSOR VALUES
   ========================================= */

float temperature = 23.10f;
float humidity = 20.10f;


/* =========================================
   REQUEST COUNTERS
   ========================================= */

int temperature_requests = 0;
int humidity_requests = 0;
int temperature_humidity_requests = 0;


/* =========================================
   CHECK OPTION VALUE
   ========================================= */

int option_contains(CoAP_Options *option, const char *text)
{
    char value[16];

    memset(value, 0, sizeof(value));

    int len = option->options_length;

    if (len > 15)
        len = 15;

    memcpy(value, option->options_value, len);

    value[len] = '\0';


    for (int i = 0; value[i] != '\0'; i++)
    {
        value[i] = tolower((unsigned char)value[i]);
    }


    if (strcmp(value, text) == 0)
        return 1;

    return 0;
}


/* =========================================
   DISPLAY SERVER MENU
   ========================================= */

void display_server_menu(int server_status)
{
    system("clear");

    printf("============================================\n");
    printf("                 SERVER MENU\n");
    printf("============================================\n");

    if (server_status == SERVER_START)
        printf("Server Status : STARTED\n");
    else
        printf("Server Status : STOPPED\n");

    printf("--------------------------------------------\n");
    printf("             CURRENT SENSOR DATA\n");
    printf("--------------------------------------------\n");

    printf("Temperature    : %.2f\n", temperature);
    printf("Humidity       : %.2f\n", humidity);

    printf("--------------------------------------------\n");
    printf("             REQUEST METRICS\n");
    printf("--------------------------------------------\n");

    printf("Temperature Requests       : %d\n",
           temperature_requests);

    printf("Humidity Requests          : %d\n",
           humidity_requests);

    printf("Temperature + Humidity     : %d\n",
           temperature_humidity_requests);

    printf("--------------------------------------------\n");

    int total_requests =
        temperature_requests +
        humidity_requests +
        temperature_humidity_requests;

    printf("Total Requests             : %d\n",
           total_requests);

    printf("============================================\n");

    printf("1. START\n");
    printf("2. STOP\n");
    printf("3. SHUTDOWN\n");

    printf("Enter choice: ");
    fflush(stdout);
}


/* =========================================
   MAIN
   ========================================= */

int main()
{
    int server_fd;

    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;

    socklen_t client_len;

    fd_set readfds;

    int server_status = SERVER_STOP;


    /* =====================================
       CREATE UDP SOCKET
       ===================================== */

    server_fd = socket(AF_INET, SOCK_DGRAM, 0);

    if (server_fd < 0)
    {
        perror("socket");
        return 1;
    }


    /* =====================================
       SERVER ADDRESS
       ===================================== */

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);


    /* =====================================
       BIND
       ===================================== */

    if (bind(server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("bind");

        close(server_fd);

        return 1;
    }


    /* =====================================
       INITIAL MENU
       ===================================== */

    display_server_menu(server_status);


    /* =====================================
       MAIN LOOP
       ===================================== */

    while (server_status != SERVER_SHUTDOWN)
    {
        FD_ZERO(&readfds);

        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(server_fd, &readfds);


        int max_fd = server_fd;

        if (STDIN_FILENO > server_fd)
            max_fd = STDIN_FILENO;


        int activity = select(max_fd + 1,
                              &readfds,
                              NULL,
                              NULL,
                              NULL);


        if (activity < 0)
        {
            perror("select");
            break;
        }


        /* =================================
           MENU INPUT
           ================================= */

        if (FD_ISSET(STDIN_FILENO, &readfds))
        {
            int choice;

            scanf("%d", &choice);


            /* =============================
               START
               ============================= */

            if (choice == 1)
            {
                server_status = SERVER_START;

                display_server_menu(server_status);
            }


            /* =============================
               STOP
               ============================= */

            else if (choice == 2)
            {
                server_status = SERVER_STOP;

                display_server_menu(server_status);
            }


            /* =============================
               SHUTDOWN
               ============================= */

            else if (choice == 3)
            {
                server_status = SERVER_SHUTDOWN;

                break;
            }


            /* =============================
               INVALID CHOICE
               ============================= */

            else
            {
                display_server_menu(server_status);
            }
        }


        /* =================================
           CLIENT REQUEST
           ================================= */

        if (FD_ISSET(server_fd, &readfds))
        {
            CoAP_Message request;
            CoAP_Message response;

            memset(&request, 0, sizeof(request));
            memset(&response, 0, sizeof(response));

            client_len = sizeof(client_addr);


            recvfrom(server_fd,
                     &request,
                     sizeof(request),
                     0,
                     (struct sockaddr *)&client_addr,
                     &client_len);


            /* =================================
               PROCESS ONLY WHEN SERVER STARTED
               ================================= */

            if (server_status == SERVER_START)
            {
                int is_temperature = 0;
                int is_humidity = 0;


                /* =================================
                   CHECK OPTION 0
                   ================================= */

                if (option_contains(&request.option[0], "temp") ||
                    option_contains(&request.option[0], "temperature"))
                {
                    is_temperature = 1;
                }

                if (option_contains(&request.option[0], "hum") ||
                    option_contains(&request.option[0], "humidity"))
                {
                    is_humidity = 1;
                }


                /* =================================
                   CHECK OPTION 1
                   ================================= */

                if (option_contains(&request.option[1], "temp") ||
                    option_contains(&request.option[1], "temperature"))
                {
                    is_temperature = 1;
                }

                if (option_contains(&request.option[1], "hum") ||
                    option_contains(&request.option[1], "humidity"))
                {
                    is_humidity = 1;
                }


                /* =================================
                   UPDATE REQUEST COUNTERS
                   ================================= */

                if (is_temperature && is_humidity)
                {
                    temperature_humidity_requests++;
                }

                else if (is_temperature)
                {
                    temperature_requests++;
                }

                else if (is_humidity)
                {
                    humidity_requests++;
                }


                /* =================================
                   RESPONSE HEADER
                   ================================= */

                response.version = 1;

                response.type = 2;

                response.token_length =
                    request.token_length;

                /*
                 * CoAP 2.05 Content
                 */
                response.code = 69;

                response.message_id =
                    request.message_id;

                response.token =
                    request.token;


                /* =================================
                   COPY OPTION
                   ================================= */

                response.option[0] =
                    request.option[0];


                /* =================================
                   PAYLOAD
                   ================================= */

                response.payload_marker = 0xFF;

                response.payload.payload_length = 4;

                uint32_t payload = 0;


                /* =================================
                   TEMPERATURE = 23.10
                   ================================= */

                if (is_temperature && !is_humidity)
                {
                    /*
                     * Temperature = 23.10
                     *
                     * Working format:
                     *
                     * FF 0A 17 00
                     */

                    uint16_t temperature_value = 0x0A17;

                    payload =
                        0xFF000000 |
                        ((uint32_t)temperature_value << 8);
                }


                /* =================================
                   HUMIDITY = 20.10
                   ================================= */

                else if (!is_temperature && is_humidity)
                {
                    /*
                     * Humidity = 20.10
                     *
                     * Same two-byte format:
                     *
                     * 14 = 20
                     * 0A = 10
                     *
                     * Payload:
                     *
                     * FF 14 0A 00
                     */

                    uint16_t humidity_value = 0x140A;

                    payload =
                        0xFF000000 |
                        ((uint32_t)humidity_value << 8);
                }


                /* =================================
                   TEMPERATURE + HUMIDITY
                   ================================= */

                else if (is_temperature && is_humidity)
                {
                    /*
                     * Combined request.
                     *
                     * Temperature payload is used.
                     */

                    uint16_t temperature_value = 0x0A17;

                    payload =
                        0xFF000000 |
                        ((uint32_t)temperature_value << 8);
                }


                /* =================================
                   NETWORK BYTE ORDER
                   ================================= */

                response.payload.payload =
                    htonl(payload);


                /* =================================
                   SEND RESPONSE TO CLIENT
                   ================================= */

                sendto(server_fd,
                       &response,
                       sizeof(response),
                       0,
                       (struct sockaddr *)&client_addr,
                       client_len);


                /* =================================
                   IMPORTANT:
                   REFRESH SERVER MENU AFTER
                   EVERY CLIENT REQUEST
                   ================================= */

                display_server_menu(server_status);
            }
        }
    }


    /* =====================================
       SHUTDOWN
       ===================================== */

    close(server_fd);

    system("clear");

    printf("Server shutdown.\n");

    return 0;
}
