// question.h - the reflection question asked at the Level 2 terminal (pure logic, no OpenGL).
// "The beam hits the splitter at 35 degrees to its normal. What is the angle of reflection?"
// The correct answer is the angle of incidence (the law of reflection); two wrong options are
// believable mistakes built from it.
#pragma once
#include "levels.h"
#include <string>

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

// ---------------------------------------------------------------------------------------------------
// The harder terminal questions of Level 2. Each case has ONE question type (LevelCase::questionType), so the
// question follows the case's data, not its position. Every number is computed from the real case data.

const float LASER_POWER_MW = 10.0f;      // what the laser emits (used by the cascaded power question)

// Everything the terminal overlay needs to show one question. All option values are stored in HUNDREDTHS of
// the unit (90 degrees = 9000, 2.5 mW = 250) so that they are exact integers and can be compared for equality.
struct TerminalQuestion {
    QuestionType type = QuestionType::Reflection;
    int         incidenceDeg = 0;          // the real angle at which this case's beam meets the splitter
    std::string text;                      // the question, ASCII only
    std::string unit;                      // "deg" or "mW"
    std::string hint;                      // shown after a wrong answer
    std::string fact;                      // real-world line shown after a correct answer
    int         options[3] = { 0, 0, 0 };  // the three answers shown as 1, 2, 3 (hundredths of the unit)
    int         correctIndex = 0;          // which option is the right one
    int         decimals = 0;              // digits after the point needed to show all options the same way (0..2)
};

// Builds the question of case `caseIndex` of `level` (Level 1 has no cases: the plain reflection question is
// returned for the incidence angle 0, which the game never shows). `seed` shuffles exactly like makeReflectionQuestion.
TerminalQuestion makeTerminalQuestion(const Level& level, int caseIndex, int seed);

// "90", "2.5" or "1.25": a value in hundredths shown with `decimals` digits after the point.
std::string formatQuestionValue(int hundredths, int decimals);
