// SPDX-License-Identifier: LicenseRef-PsionWebEmulator
// Copyright (c) 2024-2026 Joe Haines <joehaines@gmail.com>. See LICENSE.

#include "rtc_seed.h"
#include <cstdlib>
#include <ctime>

uint32_t psionInitialRtcSeconds() {
	const char *seed = std::getenv("PSION_RTC_SEED");
	if (!seed || seed[0] == 0 || (seed[0] == '1' && seed[1] == 0))
	{
		// CHANGED by Stewart Dunn, 2026: local time, was UTC, because EPOC's clock shows it as it is.
		const std::time_t now = std::time(nullptr);
		std::tm local{};
		localtime_r(&now, &local);
		return (uint32_t)(now + local.tm_gmtoff - 946684800);
	}
	if (seed[0] == '0' && seed[1] == 0)
		return 0;
	return (uint32_t)std::strtoul(seed, nullptr, 16);
}
