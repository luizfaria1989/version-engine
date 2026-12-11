#include <string>

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "estrutura/adaptadores/SystemClock.hpp"

using estrutura::adaptadores::SystemClock;
using testing::MatchesRegex;

TEST(SystemClockTest, FormatoAnoMesDiaHoraMinuto) {
    const SystemClock relogio;

    EXPECT_THAT(relogio.now(), MatchesRegex("[0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}"));
}