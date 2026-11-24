#pragma once

#include "ChessEngine/ChessSystem.h"

namespace ChessGame {

	// Fired by BoardCoordinator after a legal move is applied to the board
	struct MoveMadeEvent {
		Move  move;
		Color movedSide;
	};

	// Fired by BoardCoordinator when the whole board state is replaced, reset or load
	struct BoardChangedEvent {};

	// Fired by BoardCoordinator once when the game ends
	struct GameOverEvent {
		GameOverResult result;
		GameOverType   type;   // Draw or Win, Win means winner won
		Color          winner; // Valid only for GameOverType::Win
	};
}
