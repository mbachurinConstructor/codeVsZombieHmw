#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace std;

typedef long long LL; 
typedef double D;
typedef int I;
typedef const I ci;

constexpr LL INF  = 1LL * 1e18;

const D ASH_SPEED    = 1000.0;
const D ZOMBIE_SPEED = 400.0;
const D ASH_RANGE    = 2000.0;
const D ZOMBIE_RANGE = 400.0;

const D width_field = 16000;
const D height_field = 9000;

constexpr bool HEURISTIC = true;


// GA consts 

ci GA_HORIZON = 50; 
ci GA_POP_SIZE = 50; 
ci GA_GENERATIONS = 15; 
const D GA_MUT_RATE = 0.4;
const D GA_MUT_RANGE = 3500.0;
ci TOURNAMENT_SIZE = 6; 

// Fitness ordering 
const D DEAD_PENALTY = - 1e35; 
const D SAFETY_WEIGHT = 1e5; 

D g_bestFitness = DEAD_PENALTY;

/**
 * Save humans, destroy zombies!
 **/


// 
class Entity{
private:
    I id;
    I x_coord; 
    I y_coord;

public:
    Entity() {
        x_coord = y_coord = id = 0;
    }
    Entity(I x, I y, I I){
        x_coord = x; 
        y_coord = y;
        id = I;    
    }

    I getx() const{
        return x_coord;
    }

    I gety() const{
        return y_coord;
    }

    void movex(D valx){
        x_coord = (I)floor(D(x_coord) + valx);
    }

    void movey(D valy){
        y_coord = (I)floor(D(y_coord) + valy);
    }
    
};

struct Move {
    D tx;
    D ty;
};


typedef vector<Entity> vE;
typedef vector<Move> vM;




long long Distance(const Entity &A, const Entity &B){
    LL dx = (LL)A.getx() - (LL)B.getx();
    LL dy = (LL)A.gety() - (LL)B.gety();
    return dx * dx + dy* dy;
}

struct GameState{
    vE humans;
    vE zombies;
    
    Entity Ash;

    GameState(){
        I x;
        I y;
        cin >> x >> y; cin.ignore();

        Ash = Entity(x,y,0);

        I human_count;
        cin >> human_count; cin.ignore();
        humans.resize(human_count);

        for (I i = 0; i < human_count; i++) {
            I human_id;
            I human_x;
            I human_y;
            cin >> human_id >> human_x >> human_y; cin.ignore();

            humans[i] = Entity(human_x, human_y, human_id);
        }
        I zombie_count;
        cin >> zombie_count; cin.ignore();
        zombies.resize(zombie_count);

        for (I i = 0; i < zombie_count; i++) {
            I zombie_id;
            I zombie_x;
            I zombie_y;
            I zombie_xnext;
            I zombie_ynext;
            cin >> zombie_id >> zombie_x >> zombie_y >> zombie_xnext >> zombie_ynext; cin.ignore();

            zombies[i] = Entity(zombie_x, zombie_y, zombie_id);
        }

        // Write an action using cout. DON'T FORGET THE "<< endl"
        // To debugs: cerr << "Debug messages..." << endl;
    }

    GameState(const GameState & other) = default;

};

struct Chromosome {
    vM moves; 
    D fitness;
};


struct SimResult{
    GameState state;
    D turnScore;
};


typedef vector<Chromosome> vC;

Entity Closest(const Entity& a, const vE& S){
    LL dist = INF; 
    Entity who;


    for(auto it : S){
        LL d = Distance(a, it);

        if(d < dist){
            dist = d;
            who = it;
        }
    }
    return who;
}

Entity ClosestTargetForZombie(const Entity & z, const GameState& S){
    Entity best = S.Ash;
    LL bestDist = Distance(z, S.Ash);

    for(const auto &h : S.humans){
        LL d = Distance(z, h);
        if(d < bestDist){
            bestDist = d; 
            best = h;
        }
    }

    return best;
}

static inline D clamp(D v, D lo, D hi){
    if(v < lo) return lo; 
    if(v > hi) return hi;
    return v;
}

static inline D rnd01(){
    return (D)rand() / (D)RAND_MAX;
}

static inline D rndRange(D a, D b){
    return a + (b - a) * rnd01();
}

void moveTowards(Entity& e, D tx, D ty, D speed){
    D ex = (D)e.getx();
    D ey = (D)e.gety();

    D dx = tx - ex; 
    D dy = ty - ey; 

    D dist = sqrt(dx * dx + dy * dy);

    if(dist < 1e-9) return; 

    D step = speed; 
    if(dist <= step){
        e.movex(dx);
        e.movey(dy);
    } else{
        e.movex(dx * (step / dist));
        e.movey(dy * (step / dist));
    }
}

LL fibCombo(I n){
    static const LL F[] =  {
        0, 
        1, 2, 3, 5,8, 13, 21, 34, 55, 89, 
        144, 233, 377, 610, 987
    };

    if(n <= 0) return 0; 
    if(n >= (I)sizeof(F)/ sizeof(F[0])) return F[sizeof(F)/ sizeof(F[0]) - 1];
    return F[n];
}


D maxHypotheticalScore(const GameState &S){
    I totHumans = (I)S.humans.size();
    I totZombies = (I)S.zombies.size();
    
    if(totHumans <= 0 || totZombies <= 0) return 0.0; 

    LL humanPoIs = 10LL * totHumans * totHumans; 
    D totPoIs = 0.0;
    for(I i = 1; i <= totZombies; i++){
        totPoIs += (D)humanPoIs * (D)fibCombo(i);
    }

    return totPoIs;
}

D extinctionRisk(const GameState &S) {
    if (S.humans.empty() || S.zombies.empty()) return 0.0;

    D bestT = 1e9;
    for (const auto &h : S.humans) {
        D bestForH = 1e9;
        for (const auto &z : S.zombies) {
            D dist = sqrt((D)Distance(z, h));
            D t = dist / ZOMBIE_SPEED;
            if (t < bestForH) bestForH = t;
        }
        if (bestForH < bestT) bestT = bestForH;
    }
    return 1.0 / (1.0 + bestT); 
}

I mostEndangeredHuman(const GameState& S){
    if(S.humans.empty() || S.zombies.empty()) return -1; 

    I bestIdx = 0; 
    D bestDist = 1e18; 

    for(I i = 0; i < (I)S.humans.size(); i++){
        D minZH = 1e18; 
        for(const auto & z : S.zombies){
            D dist = sqrt((D)Distance(S.humans[i], z));
            if(dist < minZH) minZH = dist;
        } 
        if(minZH < bestDist){
            bestDist = minZH;
            bestIdx = i;
        }
    }

    return bestIdx; 
}

SimResult simulateOneTurn(const GameState& S, const Move& m){
    GameState next = S; 
    D turnScore = 0.0; 

    ci humansAtTurnStart = (I)S.humans.size();

    if(humansAtTurnStart == 0){
        return {next, 0.0};
    }

    // zombies move towards closest target 
    for(auto &z : next.zombies){
        Entity target = ClosestTargetForZombie(z, next);
        moveTowards(z, (D)target.getx(), (D)target.gety(), ZOMBIE_SPEED);
    }

    // Ash moves 
    {
        D tx = clamp(m.tx, 0.0, width_field);
        D ty = clamp(m.ty, 0.0, height_field);
        moveTowards(next.Ash, tx, ty, ASH_SPEED);
    }

    // ash kills zombies in range
    const D ashRange2 = ASH_RANGE * ASH_RANGE;
    I killedThisTurn = 0; 
    vE survivors; 
    survivors.reserve(next.zombies.size());

    for(auto& z : next.zombies){
        D d2 = Distance(next.Ash, z);

        if(d2 <= ashRange2){
            killedThisTurn ++;
        } else{
            survivors.push_back(z);
        }
    }

    next.zombies.swap(survivors);

    // get score

    if(killedThisTurn > 0 && humansAtTurnStart > 0){
        LL base = 10LL * humansAtTurnStart * humansAtTurnStart; 
        for(I i = 1; i <= killedThisTurn; i++){
            LL mult = fibCombo(i);
            turnScore += (D)base * (D)mult;
        }
    }

    // zombies kill humans 
    const D zombieRange2 = ZOMBIE_RANGE * ZOMBIE_RANGE;
    vE newHumans; 

    newHumans.reserve(next.humans.size());
    for(auto& h : next.humans){
        bool dead = false;
        for(auto & z : next.zombies){
            D d2 = (D)Distance(h, z);
            if(d2 <= zombieRange2){
                dead = true;
                break;
            }
        }

        if(!dead) newHumans.push_back(h);
    }
    next.humans.swap(newHumans);

    return {next, turnScore};
}


// greeady rescue move:
Move greedyMove(const GameState &S) {
    Move m;

    if (S.humans.empty()) {
        m.tx = S.Ash.getx();
        m.ty = S.Ash.gety();
        return m;
    }

    D bestScore = 1e18; 
    bool found = false; 
    Entity bestH, bestZ; 

    for(const auto &z : S.zombies){
        if(S.humans.empty()) break;
        Entity h = Closest(z, S.humans);

        D dZH = sqrt((D)Distance(z, h));
        D dAZ = sqrt((D)Distance(S.Ash, z));

        if(dZH <= ZOMBIE_RANGE) continue;

        D tZombie = ceil((dZH - ZOMBIE_RANGE)/ ZOMBIE_SPEED);
        D tAsh = 0.0; 
        if(dAZ > ASH_RANGE){
            tAsh = ceil((dAZ - ASH_RANGE) / ASH_SPEED);
        }

        if(tAsh > tZombie) continue;

        D slack = tZombie - tAsh;
        D score = tZombie - slack;
        
        if(score < bestScore){
            bestScore = score;
            found = true;
            bestH = h; 
            bestZ = z; 
        }
    }

    if(found){
        m.tx = bestH.getx();
        m.ty = bestH.gety();
    } else{
        I idx = mostEndangeredHuman(S); 
        if(idx >= 0){
            const Entity & h = S.humans[idx];
            m.tx = h.getx();
            m.ty = h.gety();
        } else{
            m.tx = S.Ash.getx();
            m.ty = S.Ash.gety();
        }
    }

    m.tx = clamp(m.tx, 0.0, width_field);
    m.ty = clamp(m.ty, 0.0, height_field);
    return m;
}

Chromosome buildGreedyChromosome(const GameState& start){
    Chromosome ch; 
    ch.moves.resize(GA_HORIZON);
    ch.fitness = DEAD_PENALTY;

    GameState S = start; 

    for(I i = 0; i < GA_HORIZON; i++){
        Move m = greedyMove(S);
        ch.moves[i] = m;
        
        SimResult res = simulateOneTurn(S, m);
        S = res.state; 

        if(S.humans.empty() || S.zombies.empty()){
            for(I j = i + 1; j < GA_HORIZON; j ++){
                ch.moves[j] = m;
            }
            break;
        }
    }

    return ch;
}

D evaluteChromosome(const GameState &start, Chromosome &ch){
    GameState S = start; 
    D totalScore = 0.0;

    if(S.humans.empty()){
        ch.fitness = DEAD_PENALTY;
        return ch.fitness;
    } 

    for(I i = 0; i < (I)ch.moves.size(); i++){
        if(S.humans.empty()){
            ch.fitness = DEAD_PENALTY;
            return ch.fitness; 
        } 

        if(S.zombies.empty()) break;
        

        D optimisticScore = maxHypotheticalScore(S);
        D optimisticTotal = totalScore + optimisticScore + SAFETY_WEIGHT;

        if(optimisticTotal < g_bestFitness - 1e-9){
            ch.fitness = DEAD_PENALTY;
            return ch.fitness;
        }

        SimResult res = simulateOneTurn(S, ch.moves[i]);
        totalScore += res.turnScore; 
        S = res.state; 
    }

    I H_end = (I)S.humans.size();
    if(H_end == 0){
        ch.fitness = DEAD_PENALTY;
        return ch.fitness;
    }

    // small bonus for safer positions (lower extinctionRist = safer)
    D risk = extinctionRisk(S);
    D safetyBonus = SAFETY_WEIGHT * (1.0 - risk);

    ch.fitness = totalScore + safetyBonus;

    if(ch.fitness > g_bestFitness){
        g_bestFitness = ch.fitness;
    }

    return ch.fitness;
}


Move randomMove(const GameState& G){
    Move m;

    I endangeredIdx = mostEndangeredHuman(G);

    if(endangeredIdx >= 0 && rnd01() < 0.7){
        // 
        const Entity &h = G.humans[endangeredIdx];
        m.tx = (D)h.getx() + rndRange(-GA_MUT_RANGE, GA_MUT_RANGE);
        m.ty = (D)h.gety() + rndRange(-GA_MUT_RANGE, GA_MUT_RANGE);
    } else if(!G.humans.empty() && rnd01() < 0.6){
        const Entity &h = G.humans[rand() % G.humans.size()];
        m.tx = (D)h.getx() + rndRange(-GA_MUT_RANGE, GA_MUT_RANGE);
        m.ty = (D)h.gety() + rndRange(-GA_MUT_RANGE, GA_MUT_RANGE);
    } else if(!G.zombies.empty()) {
        const Entity &z = G.zombies[rand() % G.zombies.size()];
        m.tx = (D)z.getx() + rndRange(-GA_MUT_RANGE, GA_MUT_RANGE);
        m.ty = (D)z.gety() + rndRange(-GA_MUT_RANGE, GA_MUT_RANGE);
    } else {
        m.tx = rndRange(0.0, width_field);
        m.ty = rndRange(0.0, height_field);
    }

    m.tx = clamp(m.tx, 0.0, width_field);
    m.ty = clamp(m.ty, 0.0, height_field);

    return m;
}


void initPopulation(const GameState & G, vC& pop){
    if(pop.empty()) return;

    pop[0] = buildGreedyChromosome(G);

    for(I idx = 1; idx < (I)pop.size(); ++idx){
        Chromosome &ch = pop[idx];
        ch.moves.resize(GA_HORIZON);
        for(I i = 0; i < GA_HORIZON; i ++){
            ch.moves[i] = randomMove(G);
        }
        ch.fitness = DEAD_PENALTY;
    }

}


Chromosome tournamentSelect(const vC&pop){
    Chromosome best = pop[rand() % pop.size()];
    for(I i = 1; i < TOURNAMENT_SIZE; i++){
        const Chromosome & c = pop[rand() % pop.size()];
        if(c.fitness > best.fitness) best = c; 
    }

    return best;
}

Chromosome crossover(const Chromosome &a, const Chromosome & b){
    Chromosome child; 
    child.moves.resize(GA_HORIZON);
    for(I i = 0; i < GA_HORIZON; i++){
        if(rnd01() < 0.5) child.moves[i] = a.moves[i];
        else child.moves[i] = b.moves[i];
    }
    child.fitness = DEAD_PENALTY;
    
    return child;
}


void mutate(Chromosome &ch){
    for(I i = 0; i < GA_HORIZON; i++){
        if(rnd01() < GA_MUT_RATE){
            ch.moves[i].tx += rndRange(-GA_MUT_RANGE, GA_MUT_RANGE);
            ch.moves[i].ty += rndRange(-GA_MUT_RANGE, GA_MUT_RANGE);
            ch.moves[i].tx = clamp(ch.moves[i].tx, 0.0, width_field);
            ch.moves[i].ty = clamp(ch.moves[i].ty, 0.0, height_field);
        }
    }
}


void Heuristic(){
    GameState G; 

    if(G.zombies.empty()){
        cout << G.Ash.getx() << " " << G.Ash.gety() << endl;
        return; 
    }

    static bool seeded = false; 
    if(!seeded){
        srand(42);
        seeded = true;
    }

    g_bestFitness = DEAD_PENALTY; 

    vC population(GA_POP_SIZE);
    initPopulation(G, population);

    for(auto &ch : population){
        evaluteChromosome(G, ch);
    }

    for(I gen = 0; gen < GA_GENERATIONS; gen++){
        vC newPop;
        newPop.reserve(GA_POP_SIZE);

        Chromosome best = population[0];
        for(const auto& c: population){
            if(c.fitness > best.fitness) best = c; 
        }

        newPop.push_back(best);

        while ((I)newPop.size() < GA_POP_SIZE) {
            Chromosome p1 = tournamentSelect(population);
            Chromosome p2 = tournamentSelect(population);
            Chromosome child = crossover(p1, p2);
            mutate(child);
            evaluteChromosome(G, child);

            newPop.push_back(child);
        }

        population.swap(newPop);
    }

    Chromosome best = population[0];
    for(const auto& c: population)
        if(c.fitness > best.fitness) best = c; 

    Move firstMove = best.moves[0];
    I outX = (I)clamp(firstMove.tx, 0.0, width_field);
    I outY = (I)clamp(firstMove.ty, 0.0, height_field);

    cout << outX << " " << outY << endl;
}


I main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    while (1) {
        if (HEURISTIC) Heuristic();
    }
}







pair<D, D> InterceptionPoint(Entity& Ash, Entity & H, Entity & Z){
    D a = (ZOMBIE_SPEED) * (ZOMBIE_SPEED) - (ASH_SPEED) * (ASH_SPEED);

    // x2 - x1 
    D x2_x1 = Z.getx() - Ash.getx();

    // x3 - x2 
    D x3_x2 = H.getx() - Z.getx();

    // y3 - y2 
    D y3_y2 = H.gety() - Z.gety();

    // y2 - y1 
    D y2_y1 = Z.gety() - Ash.gety();

    // sqrt ((x3 - x2)^2 + (y3 - y2)^2)
    D sqrtV = sqrt (x3_x2 * x3_x2 + y3_y2 * y3_y2);

    // expr1 
    D expr1 = x3_x2 / sqrtV;

    // expr2 
    D expr2 = y3_y2 / sqrtV;

    // b 
    D b = 2 * ZOMBIE_SPEED * ( (x2_x1) * expr1 + y2_y1 * expr2);

    // c 
    D c = x2_x1 * x2_x1 + y2_y1 * y2_y1 ;

    // t1 and t2
    D t1, t2; 

    if (b*b - 4 * a * c < 0){
        return make_pair(-1,-1);
    }

    t1 = (-b + sqrt(b*b - 4 * a * c)) / (2 * a);
    t2 = (-b - sqrt(b*b - 4 * a * c)) / (2 * a);

    D t;
    if(t1 > 0 && t2 > 0){
        t = min(t1, t2); 
    } else if(t1 > 0){
        t = t1;
    } else if(t2 > 0){
        t = t2;
    } else {
        return make_pair(-1,-1);  
    }

    D x1 = Z.getx() + ZOMBIE_SPEED * expr1 * t; 
    D y1 = Z.gety() + ZOMBIE_SPEED * expr2 * t;

    return make_pair(floor(x1), floor(y1));
}



void HeuristicOLD(){
    GameState * G = new GameState();

    if (G->zombies.empty()) {
        cout << G->Ash.getx() << " " << G->Ash.gety() << endl;
        return;
    }

    Entity& Ash = G->Ash;

    // closest zombie to a human
    Entity targetZ = G->zombies[0];
    Entity targetH = Closest(targetZ, G->humans);
    D bestScore = 1e18;

    for(const auto& z : G-> zombies){
        if(G->humans.empty()) return; 
        
        Entity closest_human = Closest(z, G->humans);

        D dZH = sqrt((D)Distance(z, closest_human));
        D dAZ = sqrt((D)Distance(Ash, z));

        D tZombie = 0.0;
        if(dZH > ZOMBIE_RANGE){
            tZombie = ceil((dZH - ZOMBIE_RANGE) / ZOMBIE_RANGE);
        } else{
            continue;
        }

        D tAsh = 0.0;
        if(dAZ > ASH_RANGE){
            tAsh = ceil((dAZ - ASH_RANGE) / ASH_SPEED);
        }

        if(tAsh > tZombie){
            continue;
        }

        D slack = tZombie - tAsh; 
        D score = tZombie * 1000.0 + max(0.0, slack);

        if(score < bestScore){
            bestScore = score; 
            targetZ = z;
            targetH = closest_human;
        }

    }

    pair<D, D> interceptPoint = InterceptionPoint(Ash, targetH, targetZ);
    

    //cout << c_Ash_zombie.getx() << " " << c_Ash_zombie.gety() << endl;
    cout << interceptPoint.first << " " << interceptPoint.second << endl;
}