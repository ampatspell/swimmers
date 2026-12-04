#!/bin/bash
# Builds, uploads and then shows the serial log until stopped with Ctrl-C or replaced by the next run. Board, options and
# port come from .vscode/arduino.yaml, like the VS Code extension's Upload. The log of an earlier run is stopped first.
# The VS Code Serial Monitor tab can't be closed from here: stop it there first, or the upload can fail because the port
# is busy.
#
# Usage: ./tools/upload.sh
set -euo pipefail
cd "$(dirname "$0")/.."

CLI="/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"
PORT_TIMEOUT_S=10

yaml_value() {
  sed -n "s/^$1:[[:space:]]*//p" .vscode/arduino.yaml | head -1
}
board=$(yaml_value board)
configuration=$(yaml_value configuration)
port=$(yaml_value port)
if [ -z "$board" ] || [ -z "$port" ]; then
  echo "board or port missing in .vscode/arduino.yaml" >&2
  exit 1
fi
fqbn="$board${configuration:+:$configuration}"
log_port=${port/#\/dev\/tty./\/dev\/cu.} # the same port, but opening it never waits for a carrier

"$CLI" compile --fqbn "$fqbn" --build-path build .

if pkill -f "^cat $log_port" 2>/dev/null; then
  echo "Stopped the running log on $log_port"
  sleep 0.5 # let it release the port
fi

# Without the property arduino-cli waits 5 s after the upload, in case the board comes back on another port.
"$CLI" upload -p "$port" --fqbn "$fqbn" --build-path build --upload-property upload.wait_for_upload_port=false .

# The port is the sketch's own USB: it's gone during the upload and comes back when the new sketch starts.
deadline=$((SECONDS + PORT_TIMEOUT_S))
until [ -e "$log_port" ]; do
  if [ "$SECONDS" -ge "$deadline" ]; then
    echo "$log_port didn't come back after the upload; is the port in .vscode/arduino.yaml still right?" >&2
    exit 1
  fi
  sleep 0.1
done

# Not arduino-cli monitor: it takes 2 s to start. The port is USB, so there's no baud rate to set.
echo "--- serial log ($log_port); Ctrl-C to stop ---"
exec cat "$log_port"
