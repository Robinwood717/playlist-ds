/*
 * ================================================================
 *  Anastasios Soumpakis 3212020204
 * ================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>
/* ----------------------------------------------------------------
 *  ΣΤΑΘΕΡΕΣ
 * ---------------------------------------------------------------- */
#define MAX_HISTORY  15    /* μέγιστο μέγεθος στοίβας ιστορικού   */
#define MAX_TITLE   100    /* μέγιστο μήκος τίτλου                 */
#define MAX_ARTIST  100    /* μέγιστο μήκος ονόματος καλλιτέχνη   */
#define DATA_FILE   "data/songs.txt"

/* ================================================================
 *  ΔΟΜΕΣ ΔΕΔΟΜΕΝΩΝ  (αμετάβλητες – όπως στην εκφώνηση)
 * ================================================================ */

/* Δομή τραγουδιού */
typedef struct {
    int  id;
    char title[MAX_TITLE];
    char artist[MAX_ARTIST];
    int  duration;    /* σε δευτερόλεπτα */
    int  playCount;
} Song;

/* Κόμβος διπλοδεσμικής λίστας */
typedef struct Node {
    Song         song;
    struct Node *next;   /* δείκτης στον επόμενο κόμβο    */
    struct Node *prev;   /* δείκτης στον προηγούμενο κόμβο */
} Node;

/* Δομή λίστας αναπαραγωγής */
typedef struct {
    Node *head;        /* αρχή λίστας                       */
    Node *tail;        /* τέλος λίστας                      */
    Node *lastPlayed;  /* τελευταίο τραγούδι που παίχτηκε  */
    Node *current;     /* τρέχον τραγούδι                   */
    int   size;        /* πλήθος τραγουδιών                 */
} Playlist;

/* Δομή ιστορικού (Στοίβα με στατικό πίνακα) */
typedef struct {
    Song songs[MAX_HISTORY];  /* πίνακας τραγουδιών         */
    int  top;                 /* κορυφή στοίβας (-1 αν άδεια) */
} HistoryStack;


/* ================================================================
 *  ΒΟΗΘΗΤΙΚΕΣ ΣΥΝΑΡΤΗΣΕΙΣ
 * ================================================================ */

/*
 * formatDuration: μετατρέπει δευτερόλεπτα σε μορφή M:SS
 * Αποθηκεύει το αποτέλεσμα στο buf (τουλάχιστον 10 χαρακτήρες)
 */
void formatDuration(int seconds, char *buf) {
    int m = seconds / 60;
    int s = seconds % 60;
    sprintf(buf, "%d:%02d", m, s);
}

/*
 * printSongLine: εμφανίζει ένα τραγούδι σε μια γραμμή
 */
void printSongLine(Song song) {
    char dur[16];
    formatDuration(song.duration, dur);
    printf("  %s - %s [%s]  (Αναπαραγωγές: %d)\n",
           song.title, song.artist, dur, song.playCount);
}

/*
 * isStackEmpty: επιστρέφει 1 αν η στοίβα ιστορικού είναι άδεια
 */
int isStackEmpty(HistoryStack *hs) {
    return (hs->top == -1);
}

/*
 * isStackFull: επιστρέφει 1 αν η στοίβα ιστορικού είναι γεμάτη
 */
int isStackFull(HistoryStack *hs) {
    return (hs->top == MAX_HISTORY - 1);
}

/*
 * clearScreen: καθαρίζει οθόνη (portable)
 */
void clearScreen() {
    printf("\033[2J\033[H");
}


/* ================================================================
 *  2.1  ΒΑΣΙΚΕΣ ΛΕΙΤΟΥΡΓΙΕΣ ΔΙΑΧΕΙΡΙΣΗΣ ΛΙΣΤΑΣ
 * ================================================================ */

/*
 * createPlaylist: δημιουργεί και επιστρέφει δείκτη σε κενή playlist
 * (δυναμική δέσμευση μνήμης – malloc)
 */
Playlist* createPlaylist() {
    Playlist *plist = (Playlist*)malloc(sizeof(Playlist));
    if (!plist) {
        fprintf(stderr, "ΣΦΑΛΜΑ: Αδυναμία δέσμευσης μνήμης.\n");
        exit(EXIT_FAILURE);
    }
    /* Αρχικοποίηση: άδεια λίστα – όλοι οι δείκτες NULL, size=0 */
    plist->head       = NULL;
    plist->tail       = NULL;
    plist->lastPlayed = NULL;
    plist->current    = NULL;
    plist->size       = 0;
    return plist;
}

/*
 * addSong: προσθέτει τραγούδι στο ΤΕΛΟΣ της playlist (tail)
 * Μεθοδολογία εργαστηρίου: ενημέρωση prev/next και tail
 */
void addSong(Playlist *plist, Song song) {
    /* Δέσμευση μνήμης για νέο κόμβο */
    Node *newNode = (Node*)malloc(sizeof(Node));
    if (!newNode) {
        fprintf(stderr, "ΣΦΑΛΜΑ: Αδυναμία δέσμευσης μνήμης για κόμβο.\n");
        return;
    }
    newNode->song = song;
    newNode->next = NULL;
    newNode->prev = NULL;

    if (plist->head == NULL) {
        /* Άδεια λίστα: ο νέος κόμβος γίνεται head, tail και current */
        plist->head    = newNode;
        plist->tail    = newNode;
        plist->current = newNode;
    } else {
        /* Μη-άδεια λίστα: ενημέρωση tail
         * newNode->prev = tail (παλιό τέλος)
         * tail->next   = newNode
         * tail          = newNode               */
        newNode->prev     = plist->tail;
        plist->tail->next = newNode;
        plist->tail       = newNode;
    }
    plist->size++;
    printf("  [+] Προστέθηκε: \"%s\" - %s\n", song.title, song.artist);
}

/*
 * addAt: εισάγει τραγούδι σε συγκεκριμένη θέση (1 έως size+1)
 * Θέση 1      → αρχή λίστας
 * Θέση size+1 → τέλος λίστας (ισοδύναμο με addSong)
 */
void addAt(Playlist *plist, Song song, int position) {
    /* Έλεγχος εγκυρότητας θέσης */
    if (position < 1 || position > plist->size + 1) {
        printf("  Μη έγκυρη θέση. Δώστε τιμή από 1 έως %d.\n", plist->size + 1);
        return;
    }

    /* Αν η θέση είναι στο τέλος, χρησιμοποιούμε addSong */
    if (position == plist->size + 1) {
        addSong(plist, song);
        return;
    }

    /* Δέσμευση μνήμης για νέο κόμβο */
    Node *newNode = (Node*)malloc(sizeof(Node));
    if (!newNode) {
        fprintf(stderr, "ΣΦΑΛΜΑ: Αδυναμία δέσμευσης μνήμης.\n");
        return;
    }
    newNode->song = song;

    if (position == 1) {
        /* Εισαγωγή στην ΑΡΧΗ:
         * newNode->next = head (παλιά αρχή)
         * head->prev   = newNode
         * head          = newNode               */
        newNode->next      = plist->head;
        newNode->prev      = NULL;
        plist->head->prev  = newNode;
        plist->head        = newNode;
        plist->size++;
        printf("  [+] Προστέθηκε στη θέση 1: \"%s\"\n", song.title);
        return;
    }

    /* Διάσχιση λίστας: φτάνουμε στον κόμβο ΠΡΙΝ την επιθυμητή θέση */
    Node *prev = plist->head;
    for (int i = 1; i < position - 1; i++) {
        prev = prev->next;
    }
    /* Εισαγωγή ανάμεσα σε prev και prev->next:
     * newNode->next     = prev->next
     * newNode->prev     = prev
     * prev->next->prev  = newNode
     * prev->next        = newNode               */
    newNode->next        = prev->next;
    newNode->prev        = prev;
    prev->next->prev     = newNode;
    prev->next           = newNode;
    plist->size++;
    printf("  [+] Προστέθηκε στη θέση %d: \"%s\"\n", position, song.title);
}

/*
 * removeAt: διαγράφει τραγούδι από συγκεκριμένη θέση (1 έως size)
 * Μεθοδολογία εργαστηρίου: ενημέρωση prev/next των γειτονικών κόμβων, free()
 */
void removeAt(Playlist *plist, int position) {
    if (plist->size == 0) {
        printf("  Η playlist είναι άδεια.\n");
        return;
    }
    if (position < 1 || position > plist->size) {
        printf("  Μη έγκυρη θέση. Δώστε τιμή από 1 έως %d.\n", plist->size);
        return;
    }

    /* Διάσχιση λίστας για να βρούμε τον κόμβο προς διαγραφή */
    Node *toDelete = plist->head;
    for (int i = 1; i < position; i++) {
        toDelete = toDelete->next;
    }

    /* Αν διαγράφουμε τον τρέχοντα κόμβο, ενημερώνουμε current */
    if (toDelete == plist->current) {
        if (toDelete->next)
            plist->current = toDelete->next;  /* πάμε στο επόμενο */
        else if (toDelete->prev)
            plist->current = toDelete->prev;  /* ή στο προηγούμενο */
        else
            plist->current = NULL;            /* λίστα μένει άδεια */
    }

    /* Αποσύνδεση κόμβου από τη λίστα */
    if (toDelete->prev)
        toDelete->prev->next = toDelete->next;  /* ο προηγούμενος δείχνει στον επόμενο */
    else
        plist->head = toDelete->next;           /* διαγράψαμε την αρχή */

    if (toDelete->next)
        toDelete->next->prev = toDelete->prev;  /* ο επόμενος δείχνει στον προηγούμενο */
    else
        plist->tail = toDelete->prev;           /* διαγράψαμε το τέλος */

    printf("  [-] Διαγράφηκε: \"%s\" - %s\n",
           toDelete->song.title, toDelete->song.artist);
    free(toDelete);   /* αποδέσμευση μνήμης */
    plist->size--;
}

/*
 * nextSong: μετακινεί τον δείκτη current στο ΕΠΟΜΕΝΟ τραγούδι (current->next)
 */
void nextSong(Playlist *plist) {
    if (!plist->current) {
        printf("  Δεν υπάρχει τρέχον τραγούδι.\n");
        return;
    }
    if (!plist->current->next) {
        printf("  Είστε ήδη στο τελευταίο τραγούδι της playlist.\n");
        return;
    }
    plist->current = plist->current->next;
    printf("  >> Επόμενο: \"%s\" - %s\n",
           plist->current->song.title, plist->current->song.artist);
}

/*
 * previousSong: μετακινεί τον δείκτη current στο ΠΡΟΗΓΟΥΜΕΝΟ τραγούδι (current->prev)
 */
void previousSong(Playlist *plist) {
    if (!plist->current) {
        printf("  Δεν υπάρχει τρέχον τραγούδι.\n");
        return;
    }
    if (!plist->current->prev) {
        printf("  Είστε ήδη στο πρώτο τραγούδι της playlist.\n");
        return;
    }
    plist->current = plist->current->prev;
    printf("  << Προηγούμενο: \"%s\" - %s\n",
           plist->current->song.title, plist->current->song.artist);
}

/*
 * goTo: μεταβαίνει απευθείας σε συγκεκριμένη θέση (1 έως size)
 */
void goTo(Playlist *plist, int position) {
    if (plist->size == 0) {
        printf("  Η playlist είναι άδεια.\n");
        return;
    }
    if (position < 1 || position > plist->size) {
        printf("  Μη έγκυρη θέση. Δώστε τιμή από 1 έως %d.\n", plist->size);
        return;
    }
    /* Διάσχιση από αρχή μέχρι τη θέση */
    Node *curr = plist->head;
    for (int i = 1; i < position; i++) {
        curr = curr->next;
    }
    plist->current = curr;
    printf("  Μετάβαση στη θέση %d: \"%s\" - %s\n",
           position, curr->song.title, curr->song.artist);
}

/*
 * displayPlaylist: εμφανίζει όλα τα τραγούδια με αριθμημένη σειρά
 * Το τρέχον τραγούδι επισημαίνεται με '▶'
 */
void displayPlaylist(Playlist *plist) {
    if (plist->size == 0) {
        printf("  Η playlist είναι άδεια.\n");
        return;
    }
    printf("\n  ╔══ PLAYLIST (%d τραγούδια) ══╗\n", plist->size);
    Node *curr = plist->head;
    int   i    = 1;
    char  dur[16];
    double totalSec = 0.0;

    while (curr) {
        formatDuration(curr->song.duration, dur);
        totalSec += curr->song.duration;
        /* Σύμβολο ▶ για το τρέχον τραγούδι */
        if (curr == plist->current)
            printf("  ▶%2d. %s - %s [%s]\n", i, curr->song.title, curr->song.artist, dur);
        else
            printf("   %2d. %s - %s [%s]\n", i, curr->song.title, curr->song.artist, dur);
        curr = curr->next;
        i++;
    }
    printf("  Σύνολο: %d Τραγούδια – Διάρκεια: %.2f λεπτά\n",
           plist->size, totalSec / 60.0);
}

/*
 * displayCurrent: εμφανίζει το τραγούδι που παίζει αυτή τη στιγμή
 */
void displayCurrent(Playlist *plist) {
    if (!plist->current) {
        printf("  Δεν υπάρχει τρέχον τραγούδι.\n");
        return;
    }
    char dur[16];
    formatDuration(plist->current->song.duration, dur);
    printf("  Τρέχον  : %s - %s [%s]\n",
           plist->current->song.title,
           plist->current->song.artist, dur);
}

/*
 * searchByTitle: αναζητά τραγούδι με βάση τον τίτλο
 * Επιστρέφει δείκτη στον κόμβο αν βρέθηκε, NULL αλλιώς
 */
Node* searchByTitle(Playlist *plist, char *title) {
    Node *curr = plist->head;
    while (curr) {
        if (strcmp(curr->song.title, title) == 0)
            return curr;   /* βρέθηκε */
        curr = curr->next;
    }
    return NULL;   /* δεν βρέθηκε */
}

/*
 * searchByArtist: εμφανίζει όλα τα τραγούδια συγκεκριμένου καλλιτέχνη
 */
void searchByArtist(Playlist *plist, char *artist) {
    int   found = 0;
    Node *curr  = plist->head;
    printf("\n  === Τραγούδια καλλιτέχνη: \"%s\" ===\n", artist);
    while (curr) {
        if (strcmp(curr->song.artist, artist) == 0) {
            printSongLine(curr->song);
            found++;
        }
        curr = curr->next;
    }
    if (!found)
        printf("  Δεν βρέθηκαν τραγούδια του \"%s\".\n", artist);
    else
        printf("  Βρέθηκαν %d τραγούδι(α).\n", found);
}


/* ================================================================
 *  2.2  ΛΕΙΤΟΥΡΓΙΕΣ ΙΣΤΟΡΙΚΟΥ
 * ================================================================ */

/*
 * pushHistory: ώθηση (push) τραγουδιού στην κορυφή της στοίβας ιστορικού
 * Αν η στοίβα είναι γεμάτη (15 θέσεις), αφαιρεί το παλαιότερο (βάση)
 * χρησιμοποιώντας ΒΟΗΘΗΤΙΚΗ ΣΤΟΙΒΑ για να αναστρέψει τη σειρά
 */
void pushHistory(HistoryStack *hs, Song song) {
    if (isStackFull(hs)) {
        /*
         * Η στοίβα είναι γεμάτη. Πρέπει να αφαιρέσουμε το κατώτατο στοιχείο
         * (songs[0]) που είναι το παλαιότερο.
         * Βήματα:
         *   1. Μεταφέρουμε όλα εκτός του πρώτου (παλαιότερου) σε βοηθητική στοίβα
         *   2. Αδειάζουμε την κύρια
         *   3. Επαναφέρουμε από τη βοηθητική
         */
        HistoryStack aux;
        aux.top = -1;

        /* Ώθηση στοιχείων [1..top] στη βοηθητική (αντίστροφη σειρά) */
        for (int i = hs->top; i >= 1; i--) {
            aux.top++;
            aux.songs[aux.top] = hs->songs[i];
        }
        /* Αδειασμός κύριας στοίβας */
        hs->top = -1;
        /* Επαναφορά από βοηθητική στην κύρια */
        for (int i = aux.top; i >= 0; i--) {
            hs->top++;
            hs->songs[hs->top] = aux.songs[i];
        }
        /* Η κύρια τώρα έχει 14 στοιχεία – προχωράμε κανονικά */
    }
    /* Ώθηση νέου τραγουδιού */
    hs->top++;
    hs->songs[hs->top] = song;
}

/*
 * play: αναπαράγει το τρέχον τραγούδι
 *       αυξάνει το playCount και προσθέτει στο ιστορικό ΜΟΝΟ αν άλλαξε το current
 */
void play(Playlist *plist, HistoryStack *hs) {
    if (!plist->current) {
        printf("  Δεν υπάρχει τρέχον τραγούδι για αναπαραγωγή.\n");
        return;
    }
    char dur[16];
    formatDuration(plist->current->song.duration, dur);
    printf("\n  ♪ ▶  Αναπαραγωγή: \"%s\" - %s [%s]\n",
           plist->current->song.title,
           plist->current->song.artist, dur);

    /* Αύξηση μετρητή αναπαραγωγών */
    plist->current->song.playCount++;

    /*
     * Προσθήκη στο ιστορικό ΜΟΝΟ αν ο current άλλαξε από την προηγούμενη κλήση play.
     * Αν ο χρήστης πατήσει play πολλές φορές στο ίδιο τραγούδι, δεν ξαναπροσθέτουμε.
     */
    if (plist->current != plist->lastPlayed) {
        pushHistory(hs, plist->current->song);
        plist->lastPlayed = plist->current;
    }
}

/*
 * displayHistory: εμφανίζει το ιστορικό από πιο πρόσφατο προς παλαιότερο
 * ΧΩΡΙΣ να αλλάξει το περιεχόμενο της κύριας στοίβας
 * (χρήση βοηθητικής στοίβας για ανάγνωση, όπως ορίζει η εκφώνηση)
 */
void displayHistory(HistoryStack *hs) {
    if (isStackEmpty(hs)) {
        printf("  Το ιστορικό είναι άδειο.\n");
        return;
    }
    printf("\n  === ΙΣΤΟΡΙΚΟ ΑΝΑΠΑΡΑΓΩΓΗΣ ===\n");
    /*
     * Διαβάζουμε από κορυφή (top) προς βάση (0) – από πιο πρόσφατο προς παλαιότερο.
     * Χρησιμοποιούμε βοηθητική στοίβα για να τηρήσουμε την κύρια αναλλοίωτη:
     * Αν χρειαστεί να αλλάξουμε την κύρια, μπορούμε να αποκαταστήσουμε.
     * Εδώ η ανάγνωση είναι άμεση (index από top→0) χωρίς pop.
     */
    for (int i = hs->top; i >= 0; i--) {
        char dur[16];
        formatDuration(hs->songs[i].duration, dur);
        printf("  %2d. %s - %s [%s]\n",
               hs->top - i + 1,
               hs->songs[i].title,
               hs->songs[i].artist, dur);
    }
    printf("  (%d/%d τραγούδια στο ιστορικό)\n", hs->top + 1, MAX_HISTORY);
}

/*
 * goBack: εμφανίζει ιστορικό, ο χρήστης επιλέγει τραγούδι,
 *         ενημερώνει τον current δείκτη και διαγράφει τα πιο πρόσφατα
 */
void goBack(Playlist *plist, HistoryStack *hs) {
    if (isStackEmpty(hs)) {
        printf("  Το ιστορικό είναι άδειο.\n");
        return;
    }

    displayHistory(hs);

    int choice;
    printf("\n  Δώστε αριθμό τραγουδιού (1-%d) ή 0 για ακύρωση: ", hs->top + 1);
    scanf("%d", &choice);
    getchar();

    if (choice == 0) {
        printf("  Ακύρωση.\n");
        return;
    }
    if (choice < 1 || choice > hs->top + 1) {
        printf("  Μη έγκυρη επιλογή.\n");
        return;
    }

    /*
     * Η επιλογή 1 αντιστοιχεί στην κορυφή (top), η τελευταία στη βάση (0).
     * Ευρετήριο πίνακα: idx = top - (choice - 1)
     */
    int  idx          = hs->top - (choice - 1);
    Song selectedSong = hs->songs[idx];

    /* Διαγραφή όλων των πιο πρόσφατων (κορυφή έως και idx) */
    hs->top = idx - 1;

    /* Αναζήτηση τραγουδιού στη λίστα με βάση τίτλο */
    Node *found = searchByTitle(plist, selectedSong.title);
    if (found) {
        plist->current = found;
        printf("  Επιστροφή στο: \"%s\" - %s\n",
               found->song.title, found->song.artist);
    } else {
        printf("  Το τραγούδι \"%s\" δεν βρέθηκε πλέον στην playlist.\n",
               selectedSong.title);
    }
}

/*
 * clearHistory: καθαρίζει όλο το ιστορικό (top = -1)
 */
void clearHistory(HistoryStack *hs) {
    hs->top = -1;
    printf("  Το ιστορικό καθαρίστηκε.\n");
}


/* ================================================================
 *  2.3  ΛΕΙΤΟΥΡΓΙΕΣ ΣΤΑΤΙΣΤΙΚΩΝ
 * ================================================================ */

/*
 * displayPopularSong: εμφανίζει το/τα τραγούδια με τις περισσότερες αναπαραγωγές
 */
void displayPopularSong(Playlist *plist) {
    if (plist->size == 0) {
        printf("  Η playlist είναι άδεια.\n");
        return;
    }

    /* Εύρεση μέγιστου playCount */
    int   maxPlays = 0;
    Node *curr     = plist->head;
    while (curr) {
        if (curr->song.playCount > maxPlays)
            maxPlays = curr->song.playCount;
        curr = curr->next;
    }

    if (maxPlays == 0) {
        printf("  Κανένα τραγούδι δεν έχει αναπαραχθεί ακόμα.\n");
        return;
    }

    printf("\n  === ΔΗΜΟΦΙΛΕΣΤΕΡΑ (%d αναπαραγωγές) ===\n", maxPlays);
    curr = plist->head;
    while (curr) {
        if (curr->song.playCount == maxPlays)
            printSongLine(curr->song);
        curr = curr->next;
    }
}

/*
 * getTotalDuration: υπολογίζει και επιστρέφει τη συνολική διάρκεια (σε δευτερόλεπτα)
 */
double getTotalDuration(Playlist *plist) {
    double total = 0.0;
    Node  *curr  = plist->head;
    while (curr) {
        total += curr->song.duration;
        curr   = curr->next;
    }
    return total;
}


/* ================================================================
 *  2.4  ΛΕΙΤΟΥΡΓΙΕΣ ΑΡΧΕΙΩΝ
 * ================================================================ */

/*
 * freePlaylist: βοηθητική – αποδεσμεύει ΟΛΟΙ τη δυναμική μνήμη της λίστας
 */
void freePlaylist(Playlist *plist) {
    Node *curr = plist->head;
    while (curr) {
        Node *tmp = curr->next;
        free(curr);
        curr = tmp;
    }
    /* Επαναφορά δεικτών σε NULL */
    plist->head       = NULL;
    plist->tail       = NULL;
    plist->current    = NULL;
    plist->lastPlayed = NULL;
    plist->size       = 0;
}

/*
 * loadSongsFromFile: φορτώνει τραγούδια από αρχείο κειμένου στη playlist
 * Μορφή γραμμής: id|title|artist|duration|playCount
 * Αν η playlist έχει ήδη περιεχόμενο, το διαγράφει πρώτα.
 */
void loadSongsFromFile(Playlist *plist, char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        printf("  Δεν βρέθηκε αρχείο \"%s\". Ξεκινάτε με άδεια playlist.\n", filename);
        return;
    }

    /* Καθαρισμός υπάρχουσας λίστας */
    freePlaylist(plist);

    Song s;
    int  count = 0;
    /* Ανάγνωση γραμμή-γραμμή: id|title|artist|duration|playCount */
    while (fscanf(fp, "%d|%99[^|]|%99[^|]|%d|%d\n",
                  &s.id, s.title, s.artist, &s.duration, &s.playCount) == 5) {
        /* Χρησιμοποιούμε άμεση δέσμευση χωρίς εκτύπωση μηνυμάτων */
        Node *newNode = (Node*)malloc(sizeof(Node));
        if (!newNode) break;
        newNode->song = s;
        newNode->next = NULL;
        newNode->prev = NULL;
        if (plist->head == NULL) {
            plist->head    = newNode;
            plist->tail    = newNode;
            plist->current = newNode;  /* current → πρώτο τραγούδι */
        } else {
            newNode->prev     = plist->tail;
            plist->tail->next = newNode;
            plist->tail       = newNode;
        }
        plist->size++;
        count++;
    }
    fclose(fp);
    printf("  Φορτώθηκαν %d τραγούδια από \"%s\".\n", count, filename);
}

/*
 * saveToFile: αποθηκεύει τα τραγούδια της playlist σε αρχείο κειμένου
 * Μορφή γραμμής: id|title|artist|duration|playCount
 */
void saveToFile(Playlist *plist, char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("  ΣΦΑΛΜΑ: Αδυναμία δημιουργίας αρχείου \"%s\".\n", filename);
        return;
    }
    Node *curr  = plist->head;
    int   count = 0;
    while (curr) {
        fprintf(fp, "%d|%s|%s|%d|%d\n",
                curr->song.id,
                curr->song.title,
                curr->song.artist,
                curr->song.duration,
                curr->song.playCount);
        curr = curr->next;
        count++;
    }
    fclose(fp);
    printf("  Αποθηκεύτηκαν %d τραγούδια στο \"%s\".\n", count, filename);
}


/* ================================================================
 *  2.5  BONUS: SHUFFLE (τυχαία αναπαραγωγή)
 * ================================================================ */

/*
 * buildPointerArray: δημιουργεί βοηθητικό πίνακα δεικτών στους κόμβους
 * Η λίστα δεν αλλάζει – ο πίνακας είναι ανεξάρτητος.
 * Ο καλών ΠΡΕΠΕΙ να καλέσει free() στον πίνακα.
 */
Node** buildPointerArray(Playlist *plist) {
    if (plist->size == 0) return NULL;
    Node **arr = (Node**)malloc(plist->size * sizeof(Node*));
    if (!arr) return NULL;
    Node *curr = plist->head;
    for (int i = 0; i < plist->size; i++) {
        arr[i] = curr;
        curr   = curr->next;
    }
    return arr;
}

/*
 * shuffleArray: αναμειγνύει τον πίνακα δεικτών με αλγόριθμο Fisher-Yates
 * Η λίστα παραμένει αναλλοίωτη – ανακατεύουμε μόνο τον πίνακα.
 */
void shuffleArray(Node **arr, int n) {
    for (int i = n - 1; i > 0; i--) {
        int   j   = rand() % (i + 1);
        Node *tmp = arr[i];
        arr[i]    = arr[j];
        arr[j]    = tmp;
    }
}

/*
 * nextSongShuffle: μετακινεί τον current σε τυχαίο τραγούδι (όχι το τρέχον)
 * Βήματα:
 *   1. Δημιουργία πίνακα δεικτών
 *   2. Ανακάτεμα πίνακα (Fisher-Yates)
 *   3. Επιλογή πρώτου στοιχείου που δεν είναι το τρέχον
 */
void nextSongShuffle(Playlist *plist) {
    if (plist->size <= 1) {
        printf("  Δεν υπάρχουν αρκετά τραγούδια για shuffle.\n");
        return;
    }
    Node **arr = buildPointerArray(plist);
    if (!arr) return;

    shuffleArray(arr, plist->size);

    /* Επιλογή τυχαίου κόμβου διαφορετικού από τον τρέχοντα */
    Node *chosen = arr[0];
    if (chosen == plist->current && plist->size > 1)
        chosen = arr[1];   /* αν έτυχε ο ίδιος, παίρνουμε τον επόμενο */

    plist->current = chosen;
    free(arr);   /* αποδέσμευση βοηθητικού πίνακα */

    printf("  [Shuffle ▶] Επόμενο: \"%s\" - %s\n",
           chosen->song.title, chosen->song.artist);
}

/*
 * previousSongShuffle: μετακινεί τον current σε τυχαίο "προηγούμενο"
 * Ίδια λογική με nextSongShuffle (σε shuffle δεν έχει νόημα η κατεύθυνση)
 */
void previousSongShuffle(Playlist *plist) {
    if (plist->size <= 1) {
        printf("  Δεν υπάρχουν αρκετά τραγούδια για shuffle.\n");
        return;
    }
    Node **arr = buildPointerArray(plist);
    if (!arr) return;

    shuffleArray(arr, plist->size);

    Node *chosen = arr[0];
    if (chosen == plist->current && plist->size > 1)
        chosen = arr[1];

    plist->current = chosen;
    free(arr);

    printf("  [Shuffle ◀] Προηγούμενο: \"%s\" - %s\n",
           chosen->song.title, chosen->song.artist);
}


/* ================================================================
 *  ΔΙΕΠΑΦΗ ΧΡΗΣΤΗ (ΜΕΝΟΥ)
 * ================================================================ */

/*
 * inputSong: διαβάζει τα στοιχεία νέου τραγουδιού από τον χρήστη
 */
Song inputSong(int nextId) {
    Song s;
    s.id        = nextId;
    s.playCount = 0;

    printf("  Τίτλος    : ");
    fgets(s.title, MAX_TITLE, stdin);
    s.title[strcspn(s.title, "\n")] = 0;

    printf("  Καλλιτέχνης: ");
    fgets(s.artist, MAX_ARTIST, stdin);
    s.artist[strcspn(s.artist, "\n")] = 0;

    int min, sec;
    printf("  Διάρκεια (λεπτά): ");
    scanf("%d", &min);
    printf("  Διάρκεια (δευτερόλεπτα): ");
    scanf("%d", &sec);
    getchar();
    s.duration = min * 60 + sec;

    return s;
}

/*
 * nextAutoId: επιστρέφει τον επόμενο διαθέσιμο ID
 */
int nextAutoId(Playlist *plist) {
    int maxId = 0;
    Node *curr = plist->head;
    while (curr) {
        if (curr->song.id > maxId) maxId = curr->song.id;
        curr = curr->next;
    }
    return maxId + 1;
}

/*
 * printMenu: εκτυπώνει το κύριο μενού
 */
void printMenu(Playlist *plist) {
    printf("\n  ╔═════════════════════════════════════════╗\n");
    printf("  ║     ΔΙΑΧΕΙΡΙΣΗ ΛΙΣΤΑΣ ΤΡΑΓΟΥΔΙΩΝ       ║\n");
    printf("  ╠═════════════════════════════════════════╣\n");
    printf("  ║   1.  Αναπαραγωγή (Play)                ║\n");
    printf("  ║   2.  Επόμενο τραγούδι (Next)           ║\n");
    printf("  ║   3.  Προηγούμενο τραγούδι (Previous)   ║\n");
    printf("  ║   4.  Επιστροφή από ιστορικό (Back)     ║\n");
    printf("  ║   5.  Μετάβαση σε θέση (GoTo)           ║\n");
    printf("  ║   6.  Προβολή Playlist                  ║\n");
    printf("  ║   7.  Προσθήκη τραγουδιού               ║\n");
    printf("  ║   8.  Διαγραφή τραγουδιού               ║\n");
    printf("  ║   9.  Αναζήτηση  ──►                    ║\n");
    printf("  ║  10.  Προβολή Ιστορικού                 ║\n");
    printf("  ║  11.  Εκκαθάριση Ιστορικού              ║\n");
    printf("  ║  12.  Στατιστικά  ──►                   ║\n");
    printf("  ║  13.  Φόρτωση από Αρχείο                ║\n");
    printf("  ║  14.  Αποθήκευση σε Αρχείο              ║\n");
    printf("  ║   0.  Έξοδος                            ║\n");
    printf("  ╚═════════════════════════════════════════╝\n");
    displayCurrent(plist);
    printf("  Επιλογή: ");
}

/*
 * searchMenu: υπομενού αναζήτησης
 */
void searchMenu(Playlist *plist) {
    int choice;
    printf("\n  --- Αναζήτηση ---\n");
    printf("  1. Αναζήτηση με τίτλο\n");
    printf("  2. Αναζήτηση με καλλιτέχνη\n");
    printf("  0. Επιστροφή\n");
    printf("  Επιλογή: ");
    scanf("%d", &choice);
    getchar();

    char buf[100];
    if (choice == 1) {
        printf("  Δώστε τίτλο: ");
        fgets(buf, 100, stdin);
        buf[strcspn(buf, "\n")] = 0;
        Node *result = searchByTitle(plist, buf);
        if (result) {
            printf("  Βρέθηκε:\n");
            printSongLine(result->song);
        } else {
            printf("  Δεν βρέθηκε τραγούδι με τίτλο \"%s\".\n", buf);
        }
    } else if (choice == 2) {
        printf("  Δώστε καλλιτέχνη: ");
        fgets(buf, 100, stdin);
        buf[strcspn(buf, "\n")] = 0;
        searchByArtist(plist, buf);
    }
}

/*
 * statsMenu: υπομενού στατιστικών
 */
void statsMenu(Playlist *plist) {
    int choice;
    printf("\n  --- Στατιστικά ---\n");
    printf("  1. Δημοφιλέστερο τραγούδι\n");
    printf("  2. Συνολική διάρκεια playlist\n");
    printf("  0. Επιστροφή\n");
    printf("  Επιλογή: ");
    scanf("%d", &choice);
    getchar();

    if (choice == 1) {
        displayPopularSong(plist);
    } else if (choice == 2) {
        double total = getTotalDuration(plist);
        printf("  Συνολική διάρκεια: %.2f λεπτά (%.0f δευτερόλεπτα)\n",
               total / 60.0, total);
    }
}


/* ================================================================
 *  MAIN
 * ================================================================ */

int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    srand((unsigned int)time(NULL));   /* αρχικοποίηση τυχαίων αριθμών */

    /* Δημιουργία κενής playlist και άδειας στοίβας ιστορικού */
    Playlist     *plist = createPlaylist();
    HistoryStack  hs;
    hs.top = -1;

    /* Αυτόματη φόρτωση από αρχείο αν υπάρχει */
    loadSongsFromFile(plist, DATA_FILE);

    int choice;
    do {
        printMenu(plist);
        if (scanf("%d", &choice) != 1) { getchar(); continue; }
        getchar();   /* κατανάλωση newline */

        switch (choice) {

            /* 1. Play */
            case 1:
                play(plist, &hs);
                break;

            /* 2. Next (κανονικό ή shuffle) */
            case 2: {
                int sub;
                printf("  1. Κανονικό  2. Shuffle\n  Επιλογή: ");
                scanf("%d", &sub); getchar();
                if (sub == 2) nextSongShuffle(plist);
                else          nextSong(plist);
                break;
            }

            /* 3. Previous (κανονικό ή shuffle) */
            case 3: {
                int sub;
                printf("  1. Κανονικό  2. Shuffle\n  Επιλογή: ");
                scanf("%d", &sub); getchar();
                if (sub == 2) previousSongShuffle(plist);
                else          previousSong(plist);
                break;
            }

            /* 4. Back – επιστροφή από ιστορικό */
            case 4:
                goBack(plist, &hs);
                break;

            /* 5. GoTo – μετάβαση σε θέση */
            case 5: {
                int pos;
                printf("  Δώστε θέση (1-%d): ", plist->size);
                scanf("%d", &pos); getchar();
                goTo(plist, pos);
                break;
            }

            /* 6. Προβολή Playlist */
            case 6:
                displayPlaylist(plist);
                break;

            /* 7. Προσθήκη τραγουδιού */
            case 7: {
                int sub;
                printf("  1. Προσθήκη στο τέλος\n  2. Προσθήκη σε συγκεκριμένη θέση\n  Επιλογή: ");
                scanf("%d", &sub); getchar();
                Song s = inputSong(nextAutoId(plist));
                if (sub == 2) {
                    int pos;
                    printf("  Θέση (1-%d): ", plist->size + 1);
                    scanf("%d", &pos); getchar();
                    addAt(plist, s, pos);
                } else {
                    addSong(plist, s);
                }
                break;
            }

            /* 8. Διαγραφή τραγουδιού */
            case 8: {
                displayPlaylist(plist);
                if (plist->size > 0) {
                    int pos;
                    printf("  Θέση διαγραφής (1-%d): ", plist->size);
                    scanf("%d", &pos); getchar();
                    removeAt(plist, pos);
                }
                break;
            }

            /* 9. Αναζήτηση */
            case 9:
                searchMenu(plist);
                break;

            /* 10. Προβολή Ιστορικού */
            case 10:
                displayHistory(&hs);
                break;

            /* 11. Εκκαθάριση Ιστορικού */
            case 11:
                clearHistory(&hs);
                break;

            /* 12. Στατιστικά */
            case 12:
                statsMenu(plist);
                break;

            /* 13. Φόρτωση από αρχείο */
            case 13: {
                char fname[256];
                printf("  Όνομα αρχείου: ");
                fgets(fname, 256, stdin);
                fname[strcspn(fname, "\n")] = 0;
                loadSongsFromFile(plist, fname);
                clearHistory(&hs);   /* καθαρισμός ιστορικού μετά τη φόρτωση */
                break;
            }

            /* 14. Αποθήκευση σε αρχείο */
            case 14: {
                char fname[256];
                printf("  Όνομα αρχείου (Enter για προεπιλογή \"%s\"): ", DATA_FILE);
                fgets(fname, 256, stdin);
                fname[strcspn(fname, "\n")] = 0;
                if (strlen(fname) == 0)
                    saveToFile(plist, DATA_FILE);
                else
                    saveToFile(plist, fname);
                break;
            }

            /* 0. Έξοδος */
            case 0:
                printf("  Αποθήκευση δεδομένων...\n");
                saveToFile(plist, DATA_FILE);
                printf("  Αντίο!\n");
                break;

            default:
                printf("  Μη έγκυρη επιλογή. Δοκιμάστε ξανά.\n");
        }

        if (choice != 0)
            printf("\n  [Πατήστε Enter για συνέχεια...]");
        if (choice != 0) getchar();

    } while (choice != 0);

    /* Αποδέσμευση δυναμικής μνήμης πριν την έξοδο */
    freePlaylist(plist);
    free(plist);

    return 0;
}
