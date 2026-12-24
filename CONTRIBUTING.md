# Contributing

This is a one-person project that I use to learn embedded work, and another pair of eyes helps.

- If something looks wrong or confusing, open an issue, or comment on the pull request that
  introduced it. Reading `core/` and `app/` critically is the most useful review.
- The issues labelled "good first issue" are real tasks I have not done yet. Some need a board.
- I work in one branch and one pull request per phase.
- To build and test on a PC: `cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure`.
- Keep `core/` free of RTOS and hardware calls, and add a test with every change there.
