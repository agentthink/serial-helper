console.log("ready");

serial.onReceive(function(text, hex) {
    logger.info("rx", hex);
    plot.addPoint(text.length, 0);
    sys.publish("UART_RX", hex);
});

sys.taskInit(function() {
    while (true) {
        var data = sys.waitUntil("UART_RX", 30000);
        if (data) {
            logger.info("task", "received " + data);
            serial.send("ok\r\n");
        }
    }
});
