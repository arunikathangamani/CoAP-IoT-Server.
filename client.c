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
    int sockfd;

    struct sockaddr_in server_addr;

    socklen_t addr_len;

    CoAP_Message message;


    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0)
    {
        perror("socket");
        return 1;
    }

    printf("Socket created\n");


    memset(&server_addr, 0, sizeof(server_addr));
    memset(&message, 0, sizeof(message));


    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    inet_pton(AF_INET,"127.0.0.1",&server_addr.sin_addr);


    // Fill CoAP message

    message.version = 1;
    message.type = 0;
    message.token_length = 1;

    message.code = 1;

    message.message_id = 100;

    message.token = 10;


    // Option 1
    message.options[0].options_delta = 1;
    message.options[0].options_length = 4;

    strcpy(message.options[0].options_value, "test");


    // Option 2
    message.options[1].options_delta = 2;
    message.options[1].options_length = 3;

    strcpy(message.options[1].options_value, "abc");


    // Payload
    message.payload_marker = 0xFF;

    message.payload.payload = 1234;

    message.payload.payload_length = sizeof(uint32_t);


    addr_len = sizeof(server_addr);


    // Send CoAP message
    sendto(sockfd,&message,sizeof(message),0,(struct sockaddr *)&server_addr,addr_len);


    printf("CoAP message sent\n");


    // Receive response
    memset(&message, 0, sizeof(message));

    recvfrom(sockfd,&message,sizeof(message),0,(struct sockaddr *)&server_addr,&addr_len);


    printf("\n--- CoAP Response Received ---\n");

    printf("Version       : %d\n", message.version);
    printf("Type          : %d\n", message.type);
    printf("Token Length  : %d\n", message.token_length);
    printf("Code          : %d\n", message.code);
    printf("Message ID    : %d\n", message.message_id);
    printf("Token         : %d\n", message.token);

    printf("Option 1      : %s\n",message.options[0].options_value);

    printf("Option 2      : %s\n",message.options[1].options_value);

    printf("Payload       : %u\n",message.payload.payload);

    printf("Payload Length: %d\n",message.payload.payload_length);


    close(sockfd);

    return 0;
}
