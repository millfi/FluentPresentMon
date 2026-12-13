## Comma-separated value (CSV) file output

### CSV file names

By default, PresentMon creates a CSV file named "PresentMon-\<Time>.csv", where "\<Time>" is the
creation time in ISO 8601 format.  To specify your own output location, use the `--output_file PATH`
command line argument.

If `--multi_csv` is used, then one CSV is created for each process captured and
`-<ProcessName>-<ProcessId>` is appended before the extension. If the name is unknown, only `-<ProcessId>` is appended.

If `--hotkey` is used, then one CSV is created for each time recording is started and "-\<Index>" is
appended to the file name.

### CSV columns

Each row describes one frame. Durations and latencies are in milliseconds. In the current format, the following options select the Present call and CPU start timestamps.

| Option | Present call | CPU start | Units |
| --- | --- | --- | --- |
| Default | `TimeInMs` | `CPUStartTimeInMs` | Milliseconds since trace start |
| `--qpc_time` | `TimeInQPC` | `CPUStartQPC` | Performance counter ticks |
| `--qpc_time_ms` | `TimeInSeconds` | `CPUStartQPCTimeInMs` | Present time is in **milliseconds** since trace start despite the header. CPU start is the performance counter converted to milliseconds. |
| `--date_time` | `TimeInDateTime` | `CPUStartDateTime` | Local date and time with nine fractional digits |

Other columns in the current format include the following. Some require the options listed below.
