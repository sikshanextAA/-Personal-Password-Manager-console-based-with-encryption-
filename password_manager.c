#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ENTRIES 100
#define MAX_FIELD_LEN 100
#define VAULT_FILE "vault.dat"

typedef struct {
    char service[MAX_FIELD_LEN];
    char username[MAX_FIELD_LEN];
    char password[MAX_FIELD_LEN];
} Entry;

Entry vault[MAX_ENTRIES];
int entry_count = 0;

// Simple XOR encryption/decryption function
void xor_crypt(char *data, size_t data_len, const char *key) {
    size_t key_len = strlen(key);
    for (size_t i = 0; i < data_len; i++) {
        data[i] ^= key[i % key_len];
    }
}

void load_vault(const char *master_password) {
    FILE *file = fopen(VAULT_FILE, "rb");
    if (!file) {
        printf("Vault file not found. A new one will be created on save.\n");
        return;
    }

    fseek(file, 0, SEEK_END);
    long fsize = ftell(file);
    fseek(file, 0, SEEK_SET);

    char *buffer = malloc(fsize);
    fread(buffer, 1, fsize, file);
    fclose(file);

    xor_crypt(buffer, fsize, master_password);

    // Check if decryption was successful with a simple magic header
    if (strncmp(buffer, "MYVAULT_OK", 10) != 0) {
        printf("!!! Invalid master password or corrupt vault file. !!!\n");
        free(buffer);
        exit(1);
    }
    
    // Parse the decrypted content
    entry_count = 0;
    char *line = strtok(buffer + 11, "\n"); // Skip header and newline
    while (line && entry_count < MAX_ENTRIES) {
        sscanf(line, "%[^,],%[^,],%[^\n]",
               vault[entry_count].service,
               vault[entry_count].username,
               vault[entry_count].password);
        entry_count++;
        line = strtok(NULL, "\n");
    }
    free(buffer);
    printf("Vault loaded successfully. %d entries.\n", entry_count);
}

void save_vault(const char *master_password) {
    char buffer[MAX_ENTRIES * MAX_FIELD_LEN * 3] = "MYVAULT_OK\n";
    char line[MAX_FIELD_LEN * 3];

    for (int i = 0; i < entry_count; i++) {
        sprintf(line, "%s,%s,%s\n", vault[i].service, vault[i].username, vault[i].password);
        strcat(buffer, line);
    }

    size_t data_len = strlen(buffer);
    xor_crypt(buffer, data_len, master_password);

    FILE *file = fopen(VAULT_FILE, "wb");
    fwrite(buffer, 1, data_len, file);
    fclose(file);
    printf("Vault saved and encrypted.\n");
}

void add_entry() {
    if (entry_count >= MAX_ENTRIES) {
        printf("Vault is full.\n"); return;
    }
    printf("Service: "); scanf("%s", vault[entry_count].service);
    printf("Username: "); scanf("%s", vault[entry_count].username);
    printf("Password: "); scanf("%s", vault[entry_count].password);
    entry_count++;
}

void get_entry() {
    char service_name[MAX_FIELD_LEN];
    printf("Enter service name to find: ");
    scanf("%s", service_name);
    for (int i = 0; i < entry_count; i++) {
        if (strcmp(vault[i].service, service_name) == 0) {
            printf("\n-- Entry Found --\n");
            printf("Service:  %s\n", vault[i].service);
            printf("Username: %s\n", vault[i].username);
            printf("Password: %s\n", vault[i].password);
            printf("-----------------\n");
            return;
        }
    }
    printf("No entry found for '%s'.\n", service_name);
}

void list_entries() {
    if (entry_count == 0) {
        printf("Vault is empty.\n"); return;
    }
    printf("\n--- Stored Services ---\n");
    for(int i = 0; i < entry_count; i++) {
        printf("- %s\n", vault[i].service);
    }
    printf("-----------------------\n");
}


int main() {
    char master_password[MAX_FIELD_LEN];
    printf("--- C Password Manager (Educational Use Only) ---\n");
    printf("Enter Master Password: ");
    // WARNING: This is insecure as it echoes the password.
    // Real applications would use platform-specific functions to hide input.
    scanf("%s", master_password);

    load_vault(master_password);
    int choice;
    while(1) {
        printf("\n1. Add Entry\n2. Get Entry\n3. List Services\n4. Save and Exit\n> ");
        scanf("%d", &choice);
        switch(choice) {
            case 1: add_entry(); break;
            case 2: get_entry(); break;
            case 3: list_entries(); break;
            case 4: save_vault(master_password); return 0;
            default: printf("Invalid choice.\n");
        }
    }
    return 0;
}