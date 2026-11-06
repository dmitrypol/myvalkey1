# Integration test: start myvalkey-server, send a RESP PING over a raw
# socket, and verify the exact reply bytes are "+PONG\r\n".
# Usage: tclsh tests/integration_test.tcl [path-to-server-binary]

# global variables
set server_bin [expr {$argc > 0 ? [lindex $argv 0] : "./myvalkey-server"}]
set host 127.0.0.1
set port 6379
set startup_timeout_ms 5000
set reply_timeout_ms 2000
set server_pid ""

proc abort_with_error {msg} {
    puts stderr "FAIL: $msg"
    stop_server
    exit 1
}

proc process_exists {pid} {
    # -0 simply checks if process exists
    expr {![catch {exec kill -0 $pid}]}
}

proc stop_server {} {
    global server_pid
    if {$server_pid ne "" && [process_exists $server_pid]} {
        catch {exec kill $server_pid}
    }
}

# Returns an open socket, or "" if nothing is listening.
proc try_connect {} {
    global host port
    if {[catch {socket $host $port} socket]} { return "" }
    return $socket
}

# retry up to 5 seconds
proc wait_for_server {} {
    global server_pid startup_timeout_ms
    set deadline [expr {[clock milliseconds] + $startup_timeout_ms}]
    while {[clock milliseconds] < $deadline} {
        if {![process_exists $server_pid]} {
            abort_with_error "server exited during startup"
        }
        set socket [try_connect]
        if {$socket ne ""} { return $socket }
        after 100
    }
    abort_with_error \
        "server did not accept connections within ${startup_timeout_ms}ms"
}

# Read exactly $len bytes, failing if they don't arrive in time.
proc read_bytes {socket len} {
    global reply_timeout_ms
    # ::reply makes it global variable
    set ::reply ""
    fconfigure $socket -blocking 0
    fileevent $socket readable [list apply {{socket len} {
        append ::reply [read $socket [expr {$len - [string length $::reply]}]]
        if {[string length $::reply] >= $len || [eof $socket]} { set ::done 1 }
    }} $socket $len]
    set timer [after $reply_timeout_ms {set ::done timeout}]
    vwait ::done
    after cancel $timer
    if {$::done eq "timeout"} {
        abort_with_error "no reply within ${reply_timeout_ms}ms"
    }
    return $::reply
}

proc send_command {socket cmd} {
    puts -nonewline $socket $cmd
    flush $socket
}

# this is where actual tests begin

# Refuse to run if another process owns the port.
set socket [try_connect]
if {$socket ne ""} {
    close $socket
    abort_with_error "port $port is already in use"
}

if {![file executable $server_bin]} {
    abort_with_error "server binary $server_bin not found"
}
set server_pid [exec $server_bin >/dev/null 2>/dev/null &]

set socket [wait_for_server]
fconfigure $socket -translation binary
send_command $socket "*1\r\n\$4\r\nPING\r\n"
set expected_reply "+PONG\r\n"
set actual_reply [read_bytes $socket [string length $expected_reply]]
close $socket

if {$actual_reply ne $expected_reply} {
    abort_with_error [format "expected %s, got %s" \
        [string map {\r \\r \n \\n} $expected_reply] \
        [string map {\r \\r \n \\n} $actual_reply]]
}
if {![process_exists $server_pid]} { abort_with_error "server died after PING" }

puts "PASS: server running (pid $server_pid), PING -> +PONG"
stop_server
exit 0
