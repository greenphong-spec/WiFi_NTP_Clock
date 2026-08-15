#pragma once

void connectWiFi();

// Starts the SNTP client and shows a placeholder. Does NOT wait for the
// first reply — loop() renders as soon as the clock becomes valid.
void startNTP();
