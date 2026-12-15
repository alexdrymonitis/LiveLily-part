#ifndef PART_CLOCK_H
#define PART_CLOCK_H

#include "utils.h"
#include <cstdint>
#include <deque>
#include <functional>

// the clock of LiveLily Part, for its click track and the beat of its score (see doc/migration_inventory.md, step 6)
// it predicts the beats as LiveLily's sequencer plays them, from the bars the part has parsed (their meters, tempi and \beatat),
// through the loop that plays and the loop called after it, so that a click is scheduled ahead of its time (sample-accurate,
// see ClickTrack) and doesn't wait for LiveLily's message of the beat (/beat), which can arrive late over a network
// the messages keep it in phase: each one is matched with the beat it predicted, and the clock follows the earliest of the latest
// offsets (a late message doesn't move it), or starts again from the message, if it doesn't match a beat it predicted
class PartClock
{
	public:
		struct Beat
		{
			uint64_t timeUs = 0;
			int loop = 0;
			int barInLoop = 0;
			// the beat of the meter in the bar, from 0, or -1 for a beat of the countdown
			int meterBeat = 0;
			// the beats left in the countdown after this one, for a beat of the countdown
			int countdownLeft = 0;
			// whether the beat is pulsed (clicked, and shown), as \beatat sets (every beat without it)
			bool pulse = true;
			bool clicked = false;
			bool shown = false;
		};

		explicit PartClock(SharedData& data) : data(data) {}

		// a beat of LiveLily (/beat), at the time it arrives, while LiveLily plays from a loop and a bar of it (/loopndx, /thisloopndx)
		// with the beats of the countdown left (/countdown), 0 for none
		void beatArrived(int meterBeat, uint64_t timeUs, int loop, int barInLoop, int countdownLeft);
		void stop();
		bool isRunning() const { return running; }
		// LiveLily stops at the end of the bar that plays (/stop, see \score.stop), so the clock predicts no beat after it
		void stopAtBarEnd() { stopping = true; }
		// the rate LiveLily plays the score at (/scorerate), e.g. 0.8 when the score follows a performer who plays slower than its tempo
		// (see \score.follow in LiveLily), from which the beats are predicted, and the beats not clicked yet are predicted again
		void setRate(double newRate);
		double getRate() const { return rate; }

		// the beats up to a time: clicked a while before it (lookahead), and shown when it is reached
		void advance(uint64_t nowUs, uint64_t lookaheadUs, const std::function<void(const Beat&)>& onClick,
				const std::function<void(const Beat&)>& onShow);

	private:
		SharedData& data;
		bool running = false;
		double rate = 1.0;
		// stopping at the end of the bar (see stopAtBarEnd()), and whether that end has been reached
		bool stopping = false;
		bool ended = false;
		// the beats predicted and not yet shown, the last one predicted, and the ones shown lately (to match the messages with)
		std::deque<Beat> coming;
		Beat last;
		std::deque<Beat> past;
		// the latest offsets of the messages from the beats they match, in microseconds
		std::deque<int64_t> offsets;

		// the beat after the last one predicted, and how long a beat of a bar lasts
		Beat nextBeat(const Beat& beat);
		uint64_t beatLengthUs(int loop, int barInLoop);
		int barOf(int loop, int barInLoop);
		bool pulsed(int bar, int meterBeat);
		void shift(int64_t us);
};

#endif
