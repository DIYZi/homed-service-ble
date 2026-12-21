FROM    127.0.0.1:5000/homed-service:latest
ARG     TARGETARCH
ADD     share /usr/share
RUN     mkdir /etc/homed
RUN     ln -s /data/homed-ble.conf /etc/homed/homed-ble.conf
RUN     ln -s /data/homed.log /var/log/homed.log
COPY    homed-ble-$TARGETARCH /usr/bin/homed-ble
CMD     ["/usr/bin/homed-ble"]
