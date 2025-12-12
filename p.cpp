#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <ctime>

using namespace std;

class Card {
public:
    enum Color {RED, GREEN, BLUE, YELLOW, BLACK}; 
    enum Value {ONE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE, TEN, SKIP, REVERSE, DRAW_TWO };

private:
    Color color;
    Value value;

public:
    Card(Color c, Value v) : color(c), value(v) {}

    Color getColor(){
        return color;
    }
    Value getValue(){
        return value; 
    }

    // Method to display card details
    void display(){
        string colorStr[] = {"Red", "Green", "Blue", "Yellow", "Black" };
        string valueStr[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9","10", "Skip", "Reverse", "Draw Two" };
        cout <<colorStr[color]<< " "<<valueStr[value];
    }

    bool matches(Card& other){
        return color == other.color || value == other.value;
    }
};

class Deck {
private:
    vector<Card> cards;

public:
    Deck() {
        for (int c = Card::RED; c <= Card::YELLOW; ++c) {
            for (int v = Card::ONE; v <= Card::DRAW_TWO; ++v) {
                cards.push_back(Card(static_cast<Card::Color>(c), static_cast<Card::Value>(v)));
                if (v != Card::TEN) { //ten has 2 cards, others have 4
                    cards.push_back(Card(static_cast<Card::Color>(c), static_cast<Card::Value>(v)));
                }
            }
        }
    }

    void shuffleDeck() {
        //random
        random_device rd;
        mt19937 g(rd());
        shuffle(cards.begin(), cards.end(), g);
    }

    Card draw() {
        if (cards.empty()) {
             for (int c = Card::RED; c <= Card::YELLOW; ++c) {
                for (int v = Card::ONE; v <= Card::DRAW_TWO; ++v) {
                    cards.push_back(Card(static_cast<Card::Color>(c), static_cast<Card::Value>(v)));
                }
            }
            shuffleDeck();
        }
        Card drawnCard = cards.back();
        cards.pop_back();
        return drawnCard;
    }

    bool isEmpty() const {
        return cards.empty();
    }
};

class Player {
protected:
    string name;
    vector<Card> hand;

public:
    Player(string n) : name(n) {}
    virtual ~Player() {}
    virtual Card* playTurn(Card& topCard) = 0;

    void drawCard(Deck& deck) {
        hand.push_back(deck.draw());
    }

    int getHandSize(){
        return hand.size();
    }

    string getName(){
        return name;
    }

    void showHand(){
        cout << name << "'s Hand:" << endl;
        for (size_t i = 0; i < hand.size(); ++i) {
            cout << i + 1 << ". ";
            hand[i].display();
            cout << endl;
        }
    }
    
    void removeCard(int index) {
        if (index >= 0 && index < hand.size()) {
            hand.erase(hand.begin() + index);
        }
    }
    
    Card& getCard(int index) {
        return hand[index];
    }
};

//human player
class HumanPlayer : public Player {
public:
    HumanPlayer(string n) : Player(n) {}

    Card* playTurn(Card& topCard) override {
        showHand();
        cout << "Top card is: ";
        topCard.display();
        cout << endl;

        vector<int> playableIndices;
        for (size_t i = 0; i < hand.size(); ++i) {
            if (hand[i].matches(topCard)) {
                playableIndices.push_back(i);
            }
        }

        if (playableIndices.empty()) {
            cout << name << " has no matching cards. Drawing a card..." << endl;
            return nullptr;
        }

        int choice;
        while (true) {
            cout << "Enter the index of the card you want to play (or 0 to draw): ";
            cin >> choice;

            if (choice == 0) {
                return nullptr; 
            }

            int actualIndex = choice - 1;
            
            bool isPlayable = false;
            for(int idx : playableIndices) {
                if(idx == actualIndex) {
                    isPlayable = true;
                    break;
                }
            }

            if (isPlayable) {
                Card* playedCard = new Card(hand[actualIndex]); 
                removeCard(actualIndex);
                return playedCard;
            } else {
                cout << "Invalid move. You can only play matching cards." << endl;
            }
        }
    }
};

//computer
class ComputerPlayer : public Player {
public:
    ComputerPlayer(string n) : Player(n) {}

    Card* playTurn(Card& topCard) override {
        cout << name << " is thinking..." << endl;
        
        for (size_t i = 0; i < hand.size(); ++i) {
            if (hand[i].matches(topCard)) {
                cout << name << " plays ";
                hand[i].display();
                cout << endl;
                Card* playedCard = new Card(hand[i]);
                removeCard(i);
                return playedCard;
            }
        }

        cout << name << " draws a card." << endl;
        return nullptr;
    }
};

class Game {
private:
    Deck deck;
    vector<Player*> players;
    Card* topCard;
    int currentPlayerIndex;
    bool directionClockwise;

public:
    Game() : currentPlayerIndex(0), directionClockwise(true) {
        deck.shuffleDeck();
        topCard = new Card(deck.draw());
    }

    ~Game() {
        delete topCard;
        for (Player* p : players) {
            delete p;
        }
    }

    void addPlayer(Player* p) {
        players.push_back(p);
        for (int i = 0; i < 7; ++i) {
            p->drawCard(deck);
        }
    }

    void start() {
        cout << "Starting Uno Game!" << endl;
        cout << "Initial Top Card: ";
        topCard->display();
        cout << endl;

        while (true) {
            Player* currentPlayer = players[currentPlayerIndex];
            cout << "\n--- " << currentPlayer->getName() << "'s Turn ---" << endl;
            
            Card* playedCard = currentPlayer->playTurn(*topCard);

            if (playedCard != nullptr) {
                delete topCard; 
                topCard = playedCard;
                
                if (currentPlayer->getHandSize() == 0) {
                    cout << "\n" << currentPlayer->getName() << " WINS!" << endl;
                    break;
                }
                if (topCard->getValue() == Card::SKIP) {
                    cout << "Next player skipped!" << endl;
                    advanceTurn();
                } else if (topCard->getValue() == Card::REVERSE) {
                    cout << "Direction reversed!" << endl;
                    directionClockwise = !directionClockwise;
                } else if (topCard->getValue() == Card::DRAW_TWO) {
                    cout << "Next player draws 2!" << endl;
                    advanceTurn();
                    players[currentPlayerIndex]->drawCard(deck);
                    players[currentPlayerIndex]->drawCard(deck);
                }
            } else {
                // Player drew a card
                currentPlayer->drawCard(deck);
            }

            advanceTurn();
        }
    }

    void advanceTurn() {
        if (directionClockwise) {
            currentPlayerIndex = (currentPlayerIndex + 1) % players.size();
        } else {
            currentPlayerIndex = (currentPlayerIndex - 1 + players.size()) % players.size();
        }
    }
};

int main() {
    srand(static_cast<unsigned int>(time(0)));
    Game game;
    game.addPlayer(new HumanPlayer("You"));
    game.addPlayer(new ComputerPlayer("CPU 1"));
    game.addPlayer(new ComputerPlayer("CPU 2"));
    game.start();
    return 0;
}
