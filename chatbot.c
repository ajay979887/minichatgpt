/*
    Mini-ChatGPT in C (Windows Friendly)
    ------------------------------------
    - Handles small talk (Hi, Hello, Bye, etc.)
    - Fixes small spelling mistakes using edit distance
    - Cleans queries like "tell me about chatgpt" -> "ChatGPT"
    - Fetches results like Google: searches Wikipedia first, then fetches summary
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

//==Utility Functions==//
void trimNewLine(char *str){
    str[strcspn(str, "\n")] ='\0';
}

void replaceSpaces(char *str) {
    for (int i = 0; str[i]; i++) {
        if (str[i] == ' ') str[i] = '_';
    }
}

void toLowerCase(char *str) {
    for (int i = 0; str[i]; i++) {
        str[i] = tolower((unsigned char)str[i]);
    }
}

//touppwercase
void toUpperCase(char *str) {
    for (int i = 0; str[i]; i++) {
        str[i] = toupper((unsigned char)str[i]);
    }
}

//tocapitalize first/
void capitalizeFirst(char *str) {
    if (str[0] != '\0')
        str[0] = toupper((unsigned char)str[0]);
}

// ===== Case-insensitive substring search
char* my_strcasestr(const char *haystack, const char *needle) {
    if (!*needle) return (char*)haystack;
    for (; *haystack; haystack++) {
        const char *h = haystack, *n = needle;
        while (*h && *n && tolower((unsigned char)*h) == tolower((unsigned char)*n)) {
            h++; n++;
        }
        if (!*n) return (char*)haystack; // found
    }
    return NULL;
}

// ===== Levenshtein Distance (spell check) =====
int min(int a, int b, int c) {
    if (a < b && a < c) return a;
    if (b < c) return b;
    return c;
}

int editDistance(const char *s1, const char *s2) {
    int len1 = strlen(s1), len2 = strlen(s2);
    int dp[len1+1][len2+1];
    for (int i = 0; i <= len1; i++) dp[i][0] = i;
    for (int j = 0; j <= len2; j++) dp[0][j] = j;
    for (int i = 1; i <= len1; i++) {
        for (int j = 1; j <= len2; j++) {
            int cost = (s1[i-1] == s2[j-1]) ? 0 : 1;
            dp[i][j] = min(dp[i-1][j] + 1, dp[i][j-1] + 1, dp[i-1][j-1] + cost);
        }
    }
    return dp[len1][len2];
}



// ===== Small Talk =====
char* correctWord(char *input) {
    static char *keywords[] = {"hi", "hello", "bye", "how are you"};
    static char corrected[100];
    int bestDist = 999, bestIndex = -1;
    for (int i = 0; i < 4; i++) {
        int dist = editDistance(input, keywords[i]);
        if (dist < bestDist) {
            bestDist = dist;
            bestIndex = i;
        }
    }
    if (bestDist <= 2) {
        strcpy(corrected, keywords[bestIndex]);
        return corrected;
    }
    return input;
}



int handleSmallTalk(char *input) {
    char temp[200];
    strcpy(temp, input);
    toLowerCase(temp);
    char *fixed = correctWord(temp);

    if (strcmp(fixed, "hi") == 0 || strcmp(fixed, "hello") == 0) {
        printf("Bot: Hello! How are you?\n");
        return 1;
    } else if (strcmp(fixed, "bye") == 0) {
        printf("Bot: Goodbye! Have a nice day!\n");
        exit(0);
    } else if (strcmp(fixed, "how are you") == 0) {
        printf("Bot: I'm just code, but I'm running fine! 😃\n");
        return 1;
    }
    return 0;
}



// ===== Query Cleaner =====
void cleanQuery(char *query) {
    char *phrases[] = {"tell me about", "who is", "what is", "define", "explain"};
    for (int i = 0; i < 5; i++) {
        char *pos = my_strcasestr(query, phrases[i]);
        if (pos) {
            memmove(query, pos + strlen(phrases[i]), strlen(pos + strlen(phrases[i])) + 1);
            while (*query == ' ') memmove(query, query+1, strlen(query));
            break;
        }
    }
    capitalizeFirst(query);
}





// ===== Wikipedia Search + Summary =====//

int fetchFromWikipedia(char *query) {
    char safeQuery[300], cmd[800];
    strcpy(safeQuery, query);///
    replaceSpaces(safeQuery);

    // Step 1: Search for best title
    sprintf(cmd, "curl -s \"https://en.wikipedia.org/w/api.php?action=query&list=search&srsearch=%s&format=json\" > search.json", safeQuery);
    system(cmd);

    FILE *fp = fopen("search.json", "r");
    if (!fp) return 0;

    char line[2000], title[300] = "";
    while (fgets(line, sizeof(line), fp)) {
        char *pos = strstr(line, "\"title\":\"");
        if (pos) {
            pos += 9; // move after "title":" 
            int i = 0;
            while (*pos && *pos != '"' && i < 299) {
                title[i++] = *pos++;
            }
            title[i] = '\0';
            break; // take first result
        }
    }

    
    fclose(fp);

    if (strlen(title) == 0) return 0;

    // Step 2: Fetch summary
    char safeTitle[400];
    strcpy(safeTitle, title);
    replaceSpaces(safeTitle);

    sprintf(cmd, "curl -s \"https://en.wikipedia.org/api/rest_v1/page/summary/%s\" > result.json", safeTitle);
    system(cmd);

    fp = fopen("result.json", "r");
    if (!fp) return 0;

    int found = 0;
    while (fgets(line, sizeof(line), fp)) {
        char *pos = strstr(line, "\"extract\"");
        if (pos) {
            pos = strchr(pos, ':');
            if (pos) {
                pos += 2;
                for (int i = strlen(pos) - 1; i >= 0; i--) {
                    if (pos[i] == '"' || pos[i] == '}') pos[i] = '\0';
                }
                printf("Bot: %s\n", pos);
                found = 1;
                break;
            }
        }
    }
    fclose(fp);
    return found;
}



// ===== Main Chat Loop =====//
int main() {
    char query[200];
    while (1) {
        printf("\nYou: ");
        fgets(query, sizeof(query), stdin);
        trimNewLine(query);

        if (handleSmallTalk(query)) continue;

        cleanQuery(query);

        if (!fetchFromWikipedia(query)) {
            printf("Bot: Sorry, I couldn't find anything about that.\n");
        }
    }
    return 0;
}









