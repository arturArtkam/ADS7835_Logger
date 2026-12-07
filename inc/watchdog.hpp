#ifndef IWDG_HPP
#define IWDG_HPP

class Iwdg
{
public:
	static void Reload() { IWDG->KR = RELOAD; }

	template<uint32_t period>
	static void Start()
	{
		static_assert(CalcPrescaler(period) <= MAX_PRESCALER, "IWDG period too big");
		IWDG->KR = UNLOCK;
		IWDG->PR = CalcPrescaler(period);
		IWDG->RLR = CalcReload(period);
		Reload();
		IWDG->KR = START;
	}

private:
	static const uint32_t LSI_FREQ = 32000;     // LSI frequency
	static const uint32_t MAX_RELOAD = 0xFFF;   // Max reload value (12 bits)
	static const uint32_t MAX_PRESCALER = 6;    // Max prescaler value

	// Convert milliseconds to LSI timer ticks
	static constexpr uint32_t Ms2Ticks(uint32_t ms) { return ms * LSI_FREQ / 1000; }

	// Convert prescaler to divider
	static constexpr uint32_t Prescaler2Divider(uint32_t prescaler) { return 1UL << (prescaler + 2); }

	// Recursive constexpr function to calculate prescaler for given interval value (in milliseconds).
	static constexpr uint32_t CalcPrescaler(uint32_t ms, uint32_t prescaler = 0)
	{
		return Ms2Ticks(ms) / Prescaler2Divider(prescaler) > MAX_RELOAD ?
				CalcPrescaler(ms, prescaler + 1) :
				prescaler;
	}

	// Calculate divider by given reload value.
	static constexpr uint32_t CalcDiv(uint32_t ms) { return Prescaler2Divider(CalcPrescaler(ms)); }

	// Calculate reload value for given interval value (in milliseconds).
	static constexpr uint32_t CalcReload(uint32_t ms)
	{
		return Ms2Ticks(ms)/CalcDiv(ms) < MAX_RELOAD ? Ms2Ticks(ms)/CalcDiv(ms) : MAX_RELOAD;
	}

	enum : uint16_t
	{
		START   = 0xCCCC,
		RELOAD  = 0xAAAA,
		UNLOCK  = 0x5555
	};
};

#endif //IWDG_HPP
