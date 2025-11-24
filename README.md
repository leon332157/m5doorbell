# M5 Doorbell

Pico W based remote controlled doorbell based on relay

Written by me and @audtheshaud

Place wifi password in `include/password.h` with `char* ssid` and `char* password`

To request IP address on mDNS, connect to M5 wifi then run 
```sh
avahi-browse  _doorbell._udp  -r -t
```