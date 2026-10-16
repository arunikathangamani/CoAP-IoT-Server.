#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 5683

// CoAP Options
typedef struct
{
    uint8_t options_delta : 4;
    uint8_t options_length : 4;
    char options_value[15];

} CoAP_Options;


// CoAP Payload
typedef struct
{
    uint32_t payload;
    uint16_t payload_length;

} CoAP_Payload;


// CoAP Message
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


int main()
{
    int server_fd;

    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;

    socklen_t addr_len;

    CoAP_Message message;


    // Create UDP socket
    server_fd = socket(AF_INET, SOCK_DGRAM, 0);

    if (server_fd < 0)
    {
        perror("socket");
        return 1;
    }

    printf("Socket created\n");


    memset(&server_addr, 0, sizeof(server_addr));
    memset(&client_addr, 0, sizeof(client_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;


    // Bind
    if (bind(server_fd,
             (struct sockaddr *)&server_addr,sizeof(server_addr)) < 0)
    {
        perror("bind");
        close(server_fd);
        return 1;
    }

    printf("Bind successful\n");
    printf("Waiting for CoAP message...\n");


    addr_len = sizeof(client_addr);
    memset(&message, 0, sizeof(message));


    // Receive CoAP message
    recvfrom(server_fd,&message,sizeof(message),0,(struct sockaddr *)&client_addr,&addr_len);


    printf("\n--- CoAP Message Received ---\n");

    printf("Version       : %d\n", message.version);
    printf("Type          : %d\n", message.type);
    printf("Token Length  : %d\n", message.token_length);
    printf("Code          : %d\n", message.code);
    printf("Message ID    : %d\n", message.message_id);
    printf("Token         : %d\n", message.token);

    printf("Option 1 : %s\n",message.options[0].options_value);

    printf("Option 2 : %s\n",message.options[1].options_value);

    printf("Payload Marker: %d\n",message.payload_marker);

    printf("Payload: %u\n",message.payload.payload);

    printf("Payload Length: %d\n",message.payload.payload_length);


    // Send same message back to client
    sendto(server_fd,&message,sizeof(message),0,(struct sockaddr *)&client_addr,addr_len);


    close(server_fd);

    return 0;
}
