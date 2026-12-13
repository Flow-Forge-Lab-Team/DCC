# CI runner

The repository variable `CI_RUNNER` switches a repo's heavy CI jobs' runner;
they run GitHub-hosted when it is unset. Change it only after lean triggers,
fast tests and a week of normal work, and only if cost or speed still
matters. Move to a managed GitHub-compatible runner by a one-PR trial on the
same head; move to a self-hosted host or another CI system only for a stated
reason.
