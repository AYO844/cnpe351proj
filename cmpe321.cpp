
#include <iostream>
#include <iomanip>
#include <string>
#include <fstream>
#include <cstdlib>

using namespace std;


int isRunning = 1;
int fcfsDone = 0;
int sjfDone = 0;
int priorityDone = 0;


struct Process {
    int burstTime;
    int arrivalTime;
    int priorityLevel;
    int queueId;
    int pid;
    int waitingTime;
    Process* next;
};

/* ---------- FUNCTION DECLARATIONS ---------- */
Process* createProcess(int, int, int, int, int);
Process* createMiniProcess(int);
Process* createResultProcess(int, int);

Process* insertBack(Process*, int, int, int, int, int);
Process* insertResultBack(Process*, int, int);

void freeList(Process*);
int countProcesses(Process*);
void sortByArrivalTime(Process**, int);

Process* deepcopyList(Process*);
Process* removeProcess(Process*, int);
Process* filterByQueue(Process*, int);

void printWaitingTimes(Process*);

Process* FCFS(Process*, Process**);
Process* SJF(Process*, Process**);


int main(int argc, char* argv[]) {

    if (argc != 3) {
        cout << "Usage: " << argv[0] << " <inputFile> <outputFile>\n";
        return 1;
    }

    string inputFile = argv[1];
    string outputFile = argv[2];

    Process* processList = NULL;
    int burst, arrival, priority, queueId;
    int pid = 1;

    ifstream input(inputFile.c_str());
    if (!input.is_open()) {
        cout << "Error opening input file\n";
        return 1;
    }

    char colon;
    while (input >> burst >> colon >> arrival >> colon >> priority >> colon >> queueId) {
        processList = insertBack(processList, burst, arrival, priority, queueId, pid++);
    }
    input.close();

    int size = countProcesses(processList);
    sortByArrivalTime(&processList, size);

    /* ---------- FCFS ---------- */
    Process* fcfsResult = NULL;
    Process* fcfsCopy = deepcopyList(processList);
    fcfsResult = FCFS(fcfsCopy, &fcfsResult);

    /* ---------- SJF ---------- */
    Process* sjfResult = NULL;
    Process* sjfCopy = deepcopyList(processList);
    sjfResult = SJF(sjfCopy, &sjfResult);

    return 0;
}


Process* createProcess(int burst, int arrival, int priority, int queueId, int pid) {
    Process* p = (Process*)malloc(sizeof(Process));
    p->burstTime = burst;
    p->arrivalTime = arrival;
    p->priorityLevel = priority;
    p->queueId = queueId;
    p->pid = pid;
    p->waitingTime = 0;
    p->next = NULL;
    return p;
}

Process* createResultProcess(int waitingTime, int pid) {
    Process* p = (Process*)malloc(sizeof(Process));
    p->burstTime = 0;
    p->arrivalTime = 0;
    p->priorityLevel = 0;
    p->queueId = 0;
    p->pid = pid;
    p->waitingTime = waitingTime;
    p->next = NULL;
    return p;
}


Process* insertBack(Process* head, int burst, int arrival, int priority, int queueId, int pid) {
    if (!head) return createProcess(burst, arrival, priority, queueId, pid);

    Process* current = head;
    while (current->next) current = current->next;
    current->next = createProcess(burst, arrival, priority, queueId, pid);
    return head;
}

Process* insertResultBack(Process* head, int waitingTime, int pid) {
    if (!head) return createResultProcess(waitingTime, pid);

    Process* current = head;
    while (current->next) current = current->next;
    current->next = createResultProcess(waitingTime, pid);
    return head;
}

void freeList(Process* head) {
    while (head) {
        Process* temp = head;
        head = head->next;
        free(temp);
    }
}

int countProcesses(Process* head) {
    int count = 0;
    while (head) {
        count++;
        head = head->next;
    }
    return count;
}


void sortByArrivalTime(Process** head, int size) {
    for (int i = 0; i < size; i++) {
        Process** current = head;
        for (int j = 0; j < size - i - 1; j++) {
            Process* first = *current;
            Process* second = first->next;
            if (first->arrivalTime > second->arrivalTime) {
                first->next = second->next;
                second->next = first;
                *current = second;
            }
            current = &(*current)->next;
        }
    }
}


Process* deepcopyList(Process* original) {
    if (!original) return NULL;

    Process* copy = createProcess(
        original->burstTime,
        original->arrivalTime,
        original->priorityLevel,
        original->queueId,
        original->pid
    );

    Process* src = original->next;
    Process* dst = copy;

    while (src) {
        dst->next = createProcess(
            src->burstTime,
            src->arrivalTime,
            src->priorityLevel,
            src->queueId,
            src->pid
        );
        dst = dst->next;
        src = src->next;
    }
    return copy;
}


Process* filterByQueue(Process* head, int qid) {
    Process* result = NULL;
    while (head) {
        if (head->queueId == qid) {
            result = insertBack(result,
                head->burstTime,
                head->arrivalTime,
                head->priorityLevel,
                head->queueId,
                head->pid
            );
        }
        head = head->next;
    }
    return result;
}


Process* removeProcess(Process* head, int pid) {
    Process* current = head;
    Process* prev = NULL;

    while (current && current->pid != pid) {
        prev = current;
        current = current->next;
    }

    if (!current) return head;

    if (!prev) head = current->next;
    else prev->next = current->next;

    free(current);
    return head;
}


void printWaitingTimes(Process* head) {
    while (head) {
        cout << head->waitingTime << " ";
        head = head->next;
    }
    cout << endl;
}


Process* FCFS(Process* processList, Process** result) {
    int currentTime = 0;

    while (processList) {
        if (currentTime < processList->arrivalTime)
            currentTime = processList->arrivalTime;

        int waiting = currentTime - processList->arrivalTime;
        *result = insertResultBack(*result, waiting, processList->pid);

        currentTime += processList->burstTime;
        processList = processList->next;
    }

    printWaitingTimes(*result);
    fcfsDone = 1;
    return *result;
}


Process* SJF(Process* processList, Process** result) {
    Process* temp = processList;

    while (temp) {
        int qid = temp->queueId;
        Process* queueList = filterByQueue(processList, qid);

        int currentTime = 0;
        int totalWT = 0;
        int count = countProcesses(queueList);

        while (count > 0) {
            Process* shortest = NULL;
            Process* iter = queueList;

            while (iter) {
                if (iter->arrivalTime <= currentTime &&
                    (!shortest || iter->burstTime < shortest->burstTime)) {
                    shortest = iter;
                }
                iter = iter->next;
            }

            if (!shortest) {
                currentTime++;
                continue;
            }

            int waiting = currentTime - shortest->arrivalTime;
            totalWT += waiting;

            *result = insertResultBack(*result, waiting, shortest->pid);

            currentTime += shortest->burstTime;
            queueList = removeProcess(queueList, shortest->pid);
            count--;
        }

        freeList(queueList);

        while (temp && temp->queueId == qid)
            temp = temp->next;
    }

    sjfDone = 1;
    return *result;
}

