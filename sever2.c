#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/select.h>


#define PORT 5683


#define SERVER_STOP      0
#define SERVER_START     1
#define SERVER_SHUTDOWN  2




// =====================================================
// CoAP Options
// =====================================================


typedef struct
{
    uint8_t options_delta : 4;
    uint8_t options_length : 4;


    char options_value[15];


} CoAP_Options;




// =====================================================
// CoAP Payload
// =====================================================


typedef struct
{
    uint32_t payload;
    uint16_t payload_length;


} CoAP_Payload;




// =====================================================
// CoAP Message
// =====================================================


typedef struct
{
    uint8_t version : 2;
    uint8_t type : 2;
    uint8_t token_length : 4;


    uint8_t code;


    uint16_t message_id;


    uint8_t token;


    CoAP_Options options[2];


    uint8_t payload_marker;


    CoAP_Payload payload;


} CoAP_Message;




// =====================================================
// MAIN
// =====================================================


int main()
{
    int server_fd;


    int server_state = SERVER_STOP;


    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;


    socklen_t client_len;


    CoAP_Message message;




    // =================================================
    // Create UDP socket
    // =================================================


    server_fd = socket(AF_INET, SOCK_DGRAM, 0);


    if (server_fd < 0)
    {
        perror("socket");
        return 1;
    }


    printf("UDP socket created\n");




    // =================================================
    // Allow port reuse
    // =================================================


    int reuse = 1;


    if (setsockopt(server_fd,
                   SOL_SOCKET,
                   SO_REUSEADDR,
                   &reuse,
                   sizeof(reuse)) < 0)
    {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }


    printf("Port reuse enabled\n");




    // =================================================
    // Server address
    // =================================================


    memset(&server_addr, 0, sizeof(server_addr));


    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;




    // =================================================
    // Bind
    // =================================================


    if (bind(server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("bind");
        close(server_fd);
        return 1;
    }


    printf("Bind successful\n");


    printf("Server running on UDP port %d\n", PORT);




    // =================================================
    // Main loop
    // =================================================


    while (1)
    {
        fd_set readfds;


        FD_ZERO(&readfds);


        FD_SET(server_fd, &readfds);
        FD_SET(STDIN_FILENO, &readfds);




        int max_fd = server_fd;


        if (STDIN_FILENO > max_fd)
            max_fd = STDIN_FILENO;




        printf("\n====================================\n");


        if (server_state == SERVER_START)
        {
            printf("SERVER STATE : START\n");
            printf("Client requests: ACCEPTED\n");
        }
        else
        {
            printf("SERVER STATE : STOP\n");
            printf("Client requests: IGNORED\n");
        }


        printf("====================================\n");


        printf("1 -> START\n");
        printf("2 -> STOP\n");
        printf("3 -> SHUTDOWN\n");


        printf("Enter choice: ");
        fflush(stdout);




        // =================================================
        // Wait for keyboard OR UDP packet
        // =================================================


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




        // =================================================
        // Keyboard
        // =================================================


        if (FD_ISSET(STDIN_FILENO, &readfds))
        {
            int choice;


            if (scanf("%d", &choice) != 1)
            {
                int c;


                while ((c = getchar()) != '\n' &&
                       c != EOF);


                continue;
            }




            if (choice == 1)
            {
                server_state = SERVER_START;


                printf("\n** SERVER STARTED **\n");
            }




            else if (choice == 2)
            {
                server_state = SERVER_STOP;


                printf("\n** SERVER STOPPED **\n");
            }




            else if (choice == 3)
            {
                server_state = SERVER_SHUTDOWN;


                printf("\n** SERVER SHUTDOWN **\n");


                break;
            }




            else
            {
                printf("Invalid choice\n");
            }
        }




        // =================================================
        // UDP packet
        // =================================================


        if (FD_ISSET(server_fd, &readfds))
        {
            memset(&message, 0, sizeof(message));


            client_len = sizeof(client_addr);




            int n = recvfrom(server_fd,
                             &message,
                             sizeof(message),
                             0,
                             (struct sockaddr *)&client_addr,
                             &client_len);




            if (n < 0)
            {
                perror("recvfrom");
                continue;
            }




            // =================================================
            // STOP STATE
            // =================================================


            if (server_state == SERVER_STOP)
            {
                printf("\nClient request received\n");
                printf("SERVER IS STOPPED\n");
                printf("Request IGNORED\n");


                continue;
            }




            // =================================================
            // START STATE
            // =================================================


            if (server_state == SERVER_START)
            {
                printf("\n");
                printf("====================================\n");
                printf("       CLIENT REQUEST RECEIVED\n");
                printf("====================================\n");


                printf("Bytes received : %d\n", n);




                // ---------------------------------------------
                // CoAP Header
                // ---------------------------------------------


                printf("\n--- CoAP Header ---\n");


                printf("Version        : %u\n",
                       message.version);


                printf("Type           : %u\n",
                       message.type);


                printf("Token Length   : %u\n",
                       message.token_length);


                printf("Code           : %u\n",
                       message.code);


                printf("Message ID     : %u\n",
                       ntohs(message.message_id));


                printf("Token          : %u\n",
                       message.token);




                // ---------------------------------------------
                // Options
                // ---------------------------------------------


                printf("\n--- CoAP Options ---\n");


                printf("Option 1 Delta : %u\n",
                       message.options[0].options_delta);


                printf("Option 1 Length: %u\n",
                       message.options[0].options_length);


                printf("Option 1 Value : %s\n",
                       message.options[0].options_value);




                printf("\nOption 2 Delta : %u\n",
                       message.options[1].options_delta);


                printf("Option 2 Length: %u\n",
                       message.options[1].options_length);


                printf("Option 2 Value : %s\n",
                       message.options[1].options_value);




                // ---------------------------------------------
                // Payload
                // ---------------------------------------------


                printf("\n--- CoAP Payload ---\n");


                printf("Payload Marker : 0x%02X\n",
                       message.payload_marker);


                printf("Payload Length : %u\n",
                       ntohs(message.payload.payload_length));


                printf("Payload Value  : %u\n",
                       ntohl(message.payload.payload));




                // ---------------------------------------------
                // Send response
                // ---------------------------------------------


                message.code = 69;


                message.payload.payload = htonl(30);


                message.payload.payload_length = htons(4);




                int sent = sendto(server_fd,
                                  &message,
                                  sizeof(message),
                                  0,
                                  (struct sockaddr *)&client_addr,
                                  client_len);




                if (sent < 0)
                {
                    perror("sendto");
                }
                else
                {
                    printf("\nResponse sent to client\n");
                }
            }
        }
    }




    // =================================================
    // Shutdown
    // =================================================


    printf("\nClosing server...\n");


    close(server_fd);


    printf("UDP socket closed\n");


    printf("Server terminated\n");


    return 0;
}
