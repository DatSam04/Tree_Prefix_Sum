/**
 * Creator: Dat Sam
 * Course: CPSC 5600
 * Assignment: HW1 - Tree Prefix Sum
 */

/*
    Run Command: g++ -std=c++17 hw1.cpp -o hw1
    Or optimization: g++ -O2 -std=c++17 -pthread hw1.cpp -o hw1
    Then: ./hw1
*/
#include <iostream>
#include <vector>
#include <chrono>
#include <future>
using namespace std;

typedef vector<int> Data;

// Base Heaper class to manage tree structure
class Heaper{
    public:
        // Constructor takes in data vector pointer and construct a tree (including interior nodes)
        Heaper(const Data* data) : n(data->size()), data(data){
            interior = new Data(n-1, 0);
        }

        //Destructor for freeing memory
        virtual ~Heaper(){
            delete interior;
        }
    protected:
        int n; //size of data, n-1 is size of interior nodes
        const Data *data; //leaf nodes
        Data *interior; //interior nodes, size = n-1

        // returns total size of tree (interior + leaf)
        virtual int size(){
            return (n-1) + n;
        }

        // returns value at index i
        virtual int value(int i){
            if(i < n - 1){
                return interior->at(i);
            } else {
                return data->at(i - (n - 1));
            }
        }

        // returns parent index of node i
        virtual int parent(int i){
            return (i - 1) / 2;
        }

        // returns true if node i is a leaf
        virtual bool isLeaf(int i){
            return i >= n - 1;
        }

        // returns left child index of node i
        virtual int left(int i) {
            return i * 2 + 1;
        }

        // returns right child index of node i
        virtual int right(int i) {
            return left(i) + 1;
        }
};

// SumHeap class derived from Heaper to compute pairwise sums and prefix sums
class SumHeap : public Heaper {
    public:
        // Constructor that initializes the SumHeap and computes pairwise sums
        SumHeap(const Data* data) : Heaper(data){
            calcSum(0, 0); //pre-run the pairwise sum at construction
        }

        // returns sum at node i
        int sum(int node=0){
            return value(node);
        }

        // computes prefix sums
        void prefixSums(Data *prefix){
            calcPrefix(0, 0, prefix, 0);
        }
    private:
        // Recursive function to calculate pairwise sums
        void calcSum(int i, int level){
            if(isLeaf(i)) return;

            // Parallelize only for upper 4 levels. Max = 16 threads
            if(level < 4){
                auto leftHandle = async(launch::async, &SumHeap::calcSum, this, left(i), level+1);
                auto rightHandle = async(launch::async, &SumHeap::calcSum, this, right(i), level+1);
                leftHandle.get();
                rightHandle.get();
            }else{
                calcSum(left(i), level + 1);
                calcSum(right(i), level + 1);
            }

            interior->at(i) = value(left(i)) + value(right(i));
        }

        // Recursive function to calculate prefix sums
        void calcPrefix(int i, int sumPrior, Data *output, int level){
            if(isLeaf(i)){
                output->at(i - (n-1)) = sumPrior + value(i);
                return;
            }

            // Parallelize only for upper 4 levels. Max = 16 threads
            if(level < 4){
                auto leftHandle = async(launch::async, &SumHeap::calcPrefix, this, left(i), sumPrior, output, level + 1);
                auto rightHandle = async(launch::async, &SumHeap::calcPrefix, this, right(i), sumPrior + sum(left(i)), output, level + 1);

                leftHandle.get();
                rightHandle.get();
            }else{
                calcPrefix(left(i), sumPrior, output, level + 1);
                calcPrefix(right(i), sumPrior + sum(left(i)), output, level + 1);
            }
        }
};

const int N = 1<<26; //2^26 == 67108864

int main(){
    Data data(N, 1);
    data[0] = 10;
    Data prefix(N, 1);
    
    //Start timer
    auto start = chrono::steady_clock::now();
    SumHeap heap(&data);
    heap.prefixSums(&prefix);

    //Stop timer
    auto end = chrono::steady_clock::now();
    auto elapsed = chrono::duration<double, milli>(end - start).count();

    int check = 10;
    for(int elem: prefix){
        if(elem != check++){
            cout << "FAILED RESULT at " << check-1;
            break;
        }
        cout << "in " << elapsed << "ms" << endl;
        return 0;
    }
}