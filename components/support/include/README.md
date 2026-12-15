# `components/support/include/`

Public include directory for the support component; it's on the include path
of every target that links `csv_sorter::support`. The headers are one level
down, in [`csv_sorter/`](csv_sorter/), so they're included as
`<csv_sorter/...>` and can't collide with other libraries' headers.
