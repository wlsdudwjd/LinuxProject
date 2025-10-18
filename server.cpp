#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>

#define BUFSIZE 4096
#define SERVERPORT 9999
#define MAXCLIENT 10

int clientList[MAXCLIENT], count = 0;

// 모든 클라이언트에게 메시지를 전송하는 함수
void send_msg(char *buf, int sock) {
    for (int i = 0; i < MAXCLIENT; i++) {
        if (clientList[i] != sock) { // 자신을 제외한 모든 클라이언트에게 메시지 전송
            send(clientList[i], buf, strlen(buf), 0);
        }
    }
}

// 서버에서 입력받은 메시지를 처리하는 스레드 함수
void *server_chat(void *arg) {
    char buf[BUFSIZE];

    while(1) {
        fgets(buf, BUFSIZE, stdin); // 서버에서 보낼 메시지 입력
        buf[strlen(buf) - 1] = '\0'; // 개행 문자 제거
        send_msg(buf, -1); // 모든 클라이언트에게 메시지 전송
    }
    pthread_exit(0);
}

// 클라이언트로부터 받은 메시지를 처리하는 스레드 함수
void *client_chat(void *arg) {
    int c_sock = *((int *)arg), len;
    char buf[BUFSIZE];

    while((len = recv(c_sock, buf, sizeof(buf), 0)) > 0) {
        buf[len] = '\0'; // 수신된 메시지의 끝에 널 문자 추가
        printf("Received message from client] %s\n", buf); // 클라이언트로부터 받은 메시지 출력
        send_msg(buf, c_sock); // 다른 모든 클라이언트에게 메시지 전송
    }

    close(c_sock); // 클라이언트 소켓 닫기

    // 클라이언트 리스트에서 해당 클라이언트 제거
    for (int i = 0; i < count; i++) {
        if (c_sock == clientList[i]) {
            break;
        }
    }

    for (; i < count - 1; i++) {
        clientList[i] = clientList[i + 1]; // 클라이언트 리스트 재정렬
    }
    count--;

    printf("Client left: %d\n", c_sock); // 클라이언트가 떠났음을 출력
    pthread_exit(0); // 스레드 종료
}

int main(void) {
    int s_sock, c_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t c_addr_size;
    pthread_t thread;

    // 소켓 생성
    s_sock = socket(AF_INET, SOCK_STREAM, 0);

    int option = 1;
    setsockopt(s_sock, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option)); // 소켓 옵션 설정

    bzero(&server_addr, sizeof(server_addr)); // 서버 주소 구조체 초기화

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVERPORT); // 서버 포트 설정
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1"); // 서버 주소 설정

    // 소켓 바인딩
    if (bind(s_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("[Server] Failed to bind a socket.");
        exit(1);
    }

    // 소켓 수신 대기 상태로 설정
    listen(s_sock, MAXCLIENT);
    printf("Server listening on port %d\n", SERVERPORT);

    // 서버 채팅 스레드 생성
    pthread_create(&thread, NULL, server_chat, NULL);

    c_addr_size = sizeof(struct sockaddr);

    // 클라이언트 연결을 수락하는 루프
    while (1) {
        c_sock = accept(s_sock, (struct sockaddr *)&client_addr, &c_addr_size);

        if (c_sock == -1) {
            perror("[Server] Can't accept a connection");
            exit(1);
        }

        clientList[count++] = c_sock; // 클라이언트 소켓을 리스트에 추가

        printf("New Client connected: %s:%d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        // 클라이언트용 채팅 스레드 생성
        pthread_create(&thread, NULL, client_chat, &c_sock);
    }

    pthread_join(thread, NULL); // 서버 채팅 스레드가 종료될 때까지 대기

    return 0;
}