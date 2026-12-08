// seriouspuck_link.h -- SeriousPuck UART output for OpenPuck (copied into the OpenPuck sketch by
// tools/build-firmware.sh). Sends the decoded Steam Controller state to the RP2040 every 4 ms.
#pragma once

void spLinkBegin();
void spLinkTask();
