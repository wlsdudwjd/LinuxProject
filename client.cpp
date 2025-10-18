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

// 서버로부터 메시지를 수신하는 스레드 함수
void* receive(void* arg) {
    int sock = *((int*)arg), len;
    char buf[BUFSIZE];

    while ((len = recv(sock, buf, sizeof(buf), 0)) > 0) {
        buf[len] = '\0'; // 수신된 메시지의 끝에 널 문자 추가
        printf("%s\n", buf); // 메시지 출력
    }

    pthread_exit(0);
}

int main(int argc, char* argv[]) {
    int c_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t c_addr_size;
    char buf[BUFSIZE], chat[BUFSIZE] = {0};
    pthread_t thread;

    if (argc != 2) {
        printf("Usage: ./client <name>\n"); // 사용법 안내 출력
        return 1;
    }

    // 소켓 생성
    c_sock = socket(AF_INET, SOCK_STREAM, 0);

    bzero(&server_addr, sizeof(server_addr)); // 서버 주소 구조체 초기화

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVERPORT); // 서버 포트 설정
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1"); // 서버 주소 설정

    // 서버에 연결
    if (connect(c_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("Failed to connect a server.");
        exit(1);
    }

    // 서버로부터 메시지를 수신할 스레드 생성
    if (pthread_create(&thread, NULL, receive, &c_sock) != 0) {
        perror("Failed to create a thread.");
        exit(1);
    }

    while(1) {
        fgets(chat, BUFSIZE, stdin); // 사용자 입력을 받아옴
        chat[strlen(chat) - 1] = '\0'; // 개행 문자 제거
        if (strcmp(chat, "exit") == 0) { // 'exit' 입력 시 종료
            printf("Exiting...\n");
            break;
        }

        snprintf(buf, sizeof(buf), "%s: %s", argv[1], chat); // 입력된 메시지에 사용자 이름 추가
        if (send(c_sock, buf, strlen(buf), 0) == -1) { // 서버에 메시지 전송
            perror("Failed to send a message.");
            exit(1);
        }
    }

    close(c_sock); // 클라이언트 소켓 닫기

    return 0;
}