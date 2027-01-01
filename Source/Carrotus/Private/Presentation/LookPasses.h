#pragma once

#include "Presentation/FramePass.h"
#include "Presentation/FramePasses.h"

/** Brings a finished picture into the window as the player wants it to look. */
void AddLookPasses(FRDGBuilder& GraphBuilder, const Carrotus::FFrameForCard& Frame, const FFrameTarget& Whole, const FFrameTarget& Window);
