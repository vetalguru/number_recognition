#!/bin/bash
# Installs the deb package on a clean system, uses both programs and removes it.
# It changes the system, so run it in a container or on a CI machine as root.
#
# check_deb.sh <deb file> <zip file with the MNIST images> <screenshot to make>

set -euo pipefail

package=$(realpath "$1")
images=$(realpath "$2")
screenshot=$(realpath -m "$3")
model=/usr/share/number_recognition/model.json

export DEBIAN_FRONTEND=noninteractive
apt-get update -q
if command -v numrec numrecognition; then
    echo "ERROR: the system is not clean" >&2
    exit 1
fi
apt-get install -yq --no-install-recommends "$package"
version=$(dpkg-deb --field "$package" Version)

# Only now, so that the package can't use what the tools install
libraries=$(ldd /usr/bin/numrec /usr/bin/numrecognition)
if grep "not found" <<< "$libraries"; then
    exit 1
fi
apt-get install -yq --no-install-recommends \
    desktop-file-utils imagemagick unzip x11-apps xauth xdotool xvfb

cd "$(mktemp -d)"
numrec --version | tee version.txt
grep -qF "$version+" version.txt

unzip -q "$images"
numrec --mode recognition --data mnist_test.csv --model "$model" \
    --result result.txt | tee output.txt
grep -qE 'Recognition accuracy: (98|99)\.' output.txt

desktop-file-validate /usr/share/applications/numrecognition.desktop
Xvfb :7 -screen 0 1024x768x24 &
server=$!
export DISPLAY=:7
sleep 2
numrecognition &
window=$!
# The title has the name of the model if the window could open it
timeout 30 xdotool search --sync --onlyvisible \
    --name '^model.json - Number recognition$'
sleep 2
import -window root "$screenshot"
kill -0 "$window"
kill "$window" "$server"

apt-get remove -yq number-recognition
test ! -e /usr/share/number_recognition
