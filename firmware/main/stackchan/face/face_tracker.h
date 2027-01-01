// Face-tracking control: a background task that grabs camera frames, runs the
// esp-dl detector, and nudges the head to keep a face centred. Gated to run only
// while the robot is idle (SetActive) and while the user switch is on (SetEnabled).
#pragma once

namespace face {

void Start();             // create the tracker task once (no-op if already started)
void SetActive(bool on);  // robot idle gate; set every tick from the stackchan task
void SetEnabled(bool on); // user on/off (voice / settings); defaults on
bool IsEnabled();
bool IsRunning();         // task started and the model has not failed

}  // namespace face
