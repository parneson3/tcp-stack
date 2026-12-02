sudo ip tuntap add dev tun0 mode tun user $USER
sudo ip link set tun0 up
sudo ip addr add 10.0.0.1/24 dev tun0
