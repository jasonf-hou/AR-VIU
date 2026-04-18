import socket

# Configuration
LISTEN_IP = "192.168.0.1"     # Listen on all interfaces
LISTEN_PORT = 9999        # Port to listen on
FORWARD_IP = '127.0.0.1'  # Destination IP to forward to
FORWARD_PORT = 9999           # Destination port to forward to
BUFFER_SIZE = 65000            # Max size of UDP packet

def udp_forwarder():
    # Create a UDP socket to listen for incoming packets
    listen_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    listen_socket.bind((LISTEN_IP, LISTEN_PORT))
    print(f"Listening for UDP packets on {LISTEN_IP}:{LISTEN_PORT}")

    # Create a UDP socket to send packets to the forward address
    forward_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    try:
        while True:
            data, addr = listen_socket.recvfrom(BUFFER_SIZE)
            print(f"Received {len(data)} bytes from {addr}, forwarding to {FORWARD_IP}:{FORWARD_PORT}")
            forward_socket.sendto(data, (FORWARD_IP, FORWARD_PORT))
    except KeyboardInterrupt:
        print("\nStopping UDP forwarder.")
    finally:
        listen_socket.close()
        forward_socket.close()

if __name__ == "__main__":
    udp_forwarder()
