BEGIN{
    FS = "\"";
    print "| Column Header          | Description |";
    print "| ---------------------- | ----------- |";
}
{
    n = split($1, a, ",")

    #printf "\n%u:%u: ", NF, n
    #for (i = 1; i <= n; ++i) printf "|%s", a[i]
    #printf("|-")
    #for (i = 2; i <= NF; ++i) printf "|%s", $i
    #printf("|\n")

    if (a[1] !~ /^PM_METRIC_/) next
    if (a[2] == "1") next

    if (NF == 1) {
        name = a[3]
        desc = a[4]
    } else if (NF == 3) {
        name = substr(a[3], 1, length($1)-1)
        desc = $2
    }

    shortname = name
    gsub(/ /, "", shortname)
    gsub(/-/, "", shortname)

    if (shortname ~ /^(CPUStartTime|DisplayLatency|DisplayedTime|PSOCompileCount|MsPSOCompileTime|PSOCompileBusyPercent)$/) next
    if (shortname == "VideoBusy" || shortname == "InstrumentedLatency") shortname = "Ms" shortname

    if (shortname == "ClickToPhotonLatency") {
        desc = desc "  When supported HW measuring devices are not available, this is the software-visible subset of the full click-to-photon latency and doesn't include:<br>&bull; time spent processing input in the keyboard/controller hardware or drivers (typically a fixed additional overhead),<br>&bull; time spent processing the output in the display hardware or drivers (typically a fixed additional overhead), and<br>&bull; a combination of display blanking interval and scan time (which varies, depending on timing and tearing)."
    }

    printf "| %-22s | %s |\n", "*" shortname "*", desc
    if (shortname == "PresentFlags") {
        print "| *VidPnSourceId*        | The display source identifier associated with the reported present. |"
        print "| *LayerIndex*           | The display layer index associated with the reported present. |"
    }
    if (shortname == "FrameType") print "| *HybridPresent*        | Whether presentation involved a cross-adapter copy. |"
}
END {
    print "| *PresentId*            | The present identifier for the VidPnSourceId and LayerIndex pair. |"
}
