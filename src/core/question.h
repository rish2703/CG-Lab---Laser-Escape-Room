// question.h - the reflection question asked at the Level 2 terminal (pure logic, no OpenGL).
// "The beam hits the splitter at 35 degrees to its normal. What is the angle of reflection?"
// The correct answer is the angle of incidence (the law of reflection); two wrong options are
// believable mistakes built from it.
#pragma once
#include "levels.h"

struct ReflectionQuestion {
    int incidenceDeg = 0;          // the angle the beam hits the splitter at (measured from its normal)
    int options[3] = { 0, 0, 0 };  // the three answers shown as 1, 2 and 3, in degrees
    int correctIndex = 0;          // which option is correct (always the one equal to incidenceDeg)
};

// Builds the question for an incidence angle (1..89 degrees). The two wrong options come from
// { 90 - i, 2 i, i / 2, 180 - i }: never equal to i, no duplicates, always between 1 and 179. `seed`
// (the case number) decides which wrong options are used and where the correct one is shown, so the
// same case always gives the same question, but the correct answer is not always option 1.
ReflectionQuestion makeReflectionQuestion(int incidenceDeg, int seed);

// The real angle at which the turret beam of case `caseIndex` hits the level's beam splitter,
// rounded to whole degrees: acos(|d . n|) with d = beam direction of the case and n = splitter normal.
// 0 if the level has no splitter.
int incidenceAtSplitterDeg(const Level& level, int caseIndex);
