import socket
ESP_IP = "10.201.194.192"
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM) #IPv4 + UDP
while True:
    msg = input("count: ")
    sock.sendto(msg.encode(), (ESP_IP,4210))