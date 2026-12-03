// EventAction.cc
#include "EventAction.hh"

#include "RunAction.hh"

void EventAction::BeginOfEventAction(const G4Event*)
{
  fEdep = 0.;
  fEdepPrimary = 0.;
}

void EventAction::EndOfEventAction(const G4Event*)
{
  fRunAction->AddEvent(fEdep, fEdepPrimary);
}
