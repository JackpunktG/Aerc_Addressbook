#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "easy_args.h"

#ifdef DEBUG
#define DEBUG_PRINT(print, ...) \
    do { \
        fprintf(stderr, "[DEBUG] %s:%d:%s(): ", __FILE__, __LINE__, __func__); \
        (printf(print, __VA_ARGS__)); \
    } while(0);
#else
#define DEBUG_PRINT(print, ...)
#endif


#define TRUE  1
#define FALSE 0

#define RETURN_CODE_0 0
#define RETURN_CODE_1 1

#define NAME_MAX  32
#define EMAIL_MAX 256


typedef struct
{
    char name[NAME_MAX];
    char email[EMAIL_MAX];
} Contact;

#define INDEX_NOT_SET   -1
#define GROUP_COUNT_MAX EMAIL_MAX/2
typedef struct
{
    char null_byte;
    char name[NAME_MAX-2];
    uint8_t count;
    uint16_t index[GROUP_COUNT_MAX];
} Group;

#define BUILD_TEST

#ifdef BUILD_TEST
#define FILEPATH    "address_book.bin"
#define FILEPATH_BK "address_book.bin.bak"
#else
#define FILEPATH    "/home/jack/Apps/aerc_addressbook/address_book.bin"
#define FILEPATH_BK "/home/jack/Apps/aerc_addressbook/address_book.bin.bak"
#endif



#define string_match(a, b) strcmp(a, b) == 0
#define string_n_match(a, b, count) strcmp(a, b, count) == 0

#define CHUCK_SIZE sizeof(Contact)

Contact* read_contact_list(uint32_t* count)
{
    int fd = open(FILEPATH, O_RDONLY);
    struct stat st;
    if (!(fstat(fd, &st) == 0))
    {
        printf("ERROR - file stats invalid\n");
        close(fd);
        return NULL;
    }

    uint64_t file_size = (uint64_t)st.st_size;
    Contact* contacts = malloc(file_size);

    if((uint64_t)read(fd, contacts, file_size) != file_size)
    {
        printf("ERROR - reading file did not produce the same byte count\n");
        free(contacts);
        close(fd);
        return NULL;
    }
    close(fd);
    *count = file_size / CHUCK_SIZE;

    return contacts;
}

static inline void print_contact(Contact contact)
{
    printf("%s <%s>\n", contact.name, contact.email);
}

static inline void print_group(Contact* address_book, uint32_t index)
{
    Group group;
    memcpy(&group, address_book +index, sizeof(Group));

    if (group.count == 0)
        printf("%s (group empty)", group.name);
    else
    {
        printf("%s <%s>", group.name, address_book[group.index[0]].email);

        for (uint8_t i = 1; i < group.count; ++i)
            printf(", <%s>", address_book[group.index[i]].email);
    }
    printf("\n");
}

static inline void _print_group(Group group, Contact* address_book)
{
    if (group.count == 0)
        printf("%s (group empty)", group.name);
    else
    {
        printf("%s <%s>", group.name, address_book[group.index[0]].email);

        for (uint8_t i = 1; i < group.count; ++i)
            printf(", <%s> id: %hu", address_book[group.index[i]].email, group.index[i]);

    }
    printf("\n");
}

uint8_t append_data_chunk(void* data_chunk)
{
    if (system("cp " FILEPATH " " FILEPATH_BK) != 0)
    {
        printf("ERROR: backup of %s failed - append of new file cancelled\n", FILEPATH);
        return FALSE;
    }

    FILE* fp = fopen(FILEPATH, "ab");
    if (fp == NULL)
    {
        printf("ERROR - %s could not be opened\n", FILEPATH);
        return FALSE;
    }

    if (fwrite(data_chunk, CHUCK_SIZE, 1, fp) != 1)
    {
        printf("ERROR: incorrect amount of items appended, check for errors and use %s\n", FILEPATH_BK);
        fclose(fp);
        return FALSE;
    }

    fclose(fp);
    return TRUE;
}

uint8_t edit_data_chunk(void* data_chunk, uint32_t index)
{
    if (system("cp " FILEPATH " " FILEPATH_BK) != 0)
    {
        printf("ERROR: backup of %s failed - edit of new file cancelled\n", FILEPATH);
        return FALSE;
    }

    FILE* fp = fopen(FILEPATH, "rb+");
    if (fp == NULL)
    {
        printf("ERROR - %s could not be opened\n", FILEPATH);
        return FALSE;
    }

    fseek(fp, index * CHUCK_SIZE, SEEK_SET);

    if (fwrite(data_chunk, CHUCK_SIZE, 1, fp) != 1)
    {
        printf("ERROR: incorrect amount of items edited, check for errors and use %s.bak\n", FILEPATH_BK);
        fclose(fp);
        return FALSE;
    }

    fclose(fp);
    return TRUE;
}

uint8_t write_new_file(Contact* contact, const uint32_t count)
{
    if (system("cp " FILEPATH " " FILEPATH_BK) != 0)
    {
        printf("ERROR: backup of %s failed - write of new file cancelled\n", FILEPATH);
        return FALSE;
    }

    FILE *fp = fopen(FILEPATH, "wb");
    if (fp == NULL)
    {
        printf("ERROR - new file could not be created\n");
        return FALSE;
    }

    if (fwrite(contact, sizeof(Contact), count, fp) != count)
    {
        printf("ERROR - incorrect amount of items written to new file\n");
        fclose(fp);
        return FALSE;
    }

    fclose(fp);
    return TRUE;
}



int32_t find_contact(Contact* address_book, uint32_t count, char* name, char* email)
{

    DEBUG_PRINT("name: %s email %s\n", name, email);
    if (name)
    {
        uint32_t i = 0;
        while (i < count)
        {
            if (string_match(address_book[i].name, name))
                return i;
            ++i;
        }
    }
    else if (email)
    {
        uint32_t i = 0;
        while (i < count)
        {
            if (string_match(address_book[i].email, email))
                return i;
            ++i;
        }
    }
    return INDEX_NOT_SET;
}

static inline uint8_t is_email(char* a)
{
    uint8_t i = 0;
    while(a[i] != '\0')
    {
        if(a[i++] == '@')
            return TRUE;
    }
    return FALSE;
}


static inline void validate_contact_index(int32_t* index, uint8_t* count)
{
    uint8_t count_adj = *count;

    for (uint8_t i = 0; i < count_adj; ++i)
    {
        if (index[i] == INDEX_NOT_SET)
            index[i--] = index[--count_adj];
    }
    *count = count_adj;
}

uint8_t add_group(Contact* address_book, const uint32_t count_contact, const char* name, char* csv_adds)
{
    if (strlen(name) > NAME_MAX -3)
        printf("WARNING - group name is bigger than %d chars, the rest will be cut off\n", NAME_MAX -3);

    int32_t* index = NULL;
    uint8_t count  = 0;
    if (csv_adds != NULL)
    {
        index       = malloc(sizeof(int32_t)*(GROUP_COUNT_MAX));
        char* token = strtok(csv_adds, ",");
        while (token != NULL)
        {
            if (is_email(token))
                index[count++] = find_contact(address_book, count_contact, NULL, token);
            else
                index[count++] = find_contact(address_book, count_contact, token, NULL);

            token = strtok(NULL, ",");
            if (count == GROUP_COUNT_MAX)
            {
                printf("WARNING: max number of contacts in group hit (%d)\n", GROUP_COUNT_MAX);
                break;
            }
        }
        validate_contact_index(index, &count);
        if (count == 0)
        {
            printf("WARNING: no new vaild contacts found\n");
            free(index);
        }
    }

    Group g = {0};
    strncpy(g.name, name, NAME_MAX -3);
    g.count = count;
    if (count > 0)
    {
        for (uint8_t i = 0; i < count; ++i)
            g.index[i] = (uint16_t)index[i];
        free(index);
    }

    DEBUG_PRINT("new group added g.name: %s, %hhu\n", g.name, g.count);

    if (append_data_chunk((void*)&g))
        return TRUE;
    else
        return FALSE;

}

uint8_t email_is_valid(char* email)
{
    if (strlen(email) > EMAIL_MAX)
    {
        printf("ERROR - email is bigger than %d chars\n", EMAIL_MAX -1);
        return FALSE;
    }

    uint8_t i     = 0;
    uint8_t found = 0;
    while (email[i] != '\0')
    {
        if (email[i] == ',')
        {
            printf("ERROR - email contains invalid char: ','\n");
            return 0;
        }
        if(email[i] == '@')
            found = 1;
        ++i;
    }
    if (!found)
    {
        printf("ERROR - email does not contain '@'\n");
        return FALSE;
    }

    return TRUE;
}

uint8_t name_is_valid(char* name)
{
    if (strlen(name) > NAME_MAX -1)
        printf("WARNING - name is bigger than %d chars, the rest will be cut off\n", NAME_MAX -1);

    uint8_t i = 0;
    while(name[i] != '\0')
    {
        if (name[i] == ',')
        {
            printf("ERROR - name contains invalid char: ','\n");
            return 0;
        }
        ++i;
    }
    return TRUE;
}

uint8_t add_contact(char* name, char* email)
{

    if (name_is_valid(name) && email_is_valid(email))
    {
        Contact c = {0};

        strncpy(c.name, name, NAME_MAX -1);
        strncpy(c.email, email, EMAIL_MAX -1);

        if (append_data_chunk((void*)&c))
            return RETURN_CODE_0;
        else
            return RETURN_CODE_1;
    }
    else
        return RETURN_CODE_1;
}

uint8_t delete_contact(const char* input)
{
    uint32_t count;
    Contact* address_book = read_contact_list(&count);

    int32_t old_index;

    if (is_email((char*)input))
        old_index = find_contact(address_book, count, NULL, (char*)input);
    else
        old_index = find_contact(address_book, count, (char*)input, NULL);

    if (old_index == INDEX_NOT_SET)
    {
        free(address_book);
        printf("ERROR: no contact found with %s %s\n", is_email((char*)input) ? "email:" : "name:", input);
        return RETURN_CODE_1;
    }

    const uint16_t replacement_index = (uint16_t)old_index;

    const uint32_t last_index = count -1;

    /* if the last entry is a contact, adjust groups preparing for the move */
    uint8_t is_contact = (address_book[last_index].name[0] != '\0');

    for (uint32_t i = 0; i < last_index; ++i)
    {
        if (address_book[i].name[0] == '\0')
        {
            Group group;
            memcpy(&group, address_book + i, sizeof(Group));
            for (uint8_t k = 0; k < group.count; ++k)
            {
                if (group.index[k] == replacement_index)
                    group.index[k--] = group.index[--group.count];

                // overriding with new contacts position
                if (is_contact && group.index[k] == last_index)
                    group.index[k] = replacement_index;
            }
            memcpy(address_book + i, &group, sizeof(group));
        }
    }
    memcpy(address_book + replacement_index, address_book + last_index, CHUCK_SIZE);

    if (write_new_file(address_book, last_index))
        printf("Contact sucessfully deleted\n");

    return RETURN_CODE_0;
}

void print_all()
{
    uint32_t count;
    Contact* address_book = read_contact_list(&count);

    if (!address_book)
        return;
    if (count > 0)
    {
        for (uint32_t i = 0; i < count; ++i)
        {
            if (address_book[i].name[0] == '\0')
                print_group(address_book, i);
            else
                print_contact(address_book[i]);
        }
    }
    else
        printf("Address book is empty\n");

    free(address_book);

}


static inline uint8_t group_exists(const Contact* contact, const uint32_t count, uint32_t* index, const char* group)
{
    for(uint32_t i = 0; i < count; ++i)
    {
        if (contact[i].name[0] == '\0')
        {
            if (string_match(contact[i].name +1, group))
            {
                *index = i;
                return TRUE;
            }
        }
    }
    return FALSE;
}

enum : uint8_t
{
    GROUP_ADD,
    GROUP_REMOVE,
    GROUP_DELETE
};

void edit_group_contacts(Contact* address_book, const uint32_t count_contact, const uint32_t group_index, char* csv_adds)
{
    Group group;
    memcpy(&group, address_book + group_index, sizeof(Group));

    int32_t* index = malloc(sizeof(int32_t)*(GROUP_COUNT_MAX));;
    uint8_t count  = 0;
    char* token    = strtok(csv_adds, ",");
    while (token != NULL)
    {
        if (is_email(token))
            index[count++] = find_contact(address_book, count_contact, NULL, token);
        else
            index[count++] = find_contact(address_book, count_contact, token, NULL);

        token = strtok(NULL, ",");
        if (count + group.count == GROUP_COUNT_MAX)
        {
            printf("WARNING: max number of contacts in group hit (%d)\n", GROUP_COUNT_MAX);
            break;
        }
    }
    validate_contact_index(index, &count);
    if (count == 0)
    {
        free(index);
        printf("WARNING: no new vaild contacts found\n");
        return;
    }

    for (uint8_t i = 0; i < count; ++i)
        group.index[group.count++] = (uint16_t)index[i];
    free(index);

    DEBUG_PRINT("new group added group.name: %s, %hhu\n", group.name, group.count);

    if (edit_data_chunk((void*)&group, group_index))
    {
        printf("Group %s sucessfully updated\n", group.name);
        _print_group(group, address_book);
    }
}

void remove_group_contacts(Contact* address_book, const uint32_t count_contact, const uint32_t group_index, char* csv_adds)
{
    Group group;
    memcpy(&group, address_book + group_index, sizeof(Group));

    char* token    = strtok(csv_adds, ",");
    uint8_t change = 0;
    while (token != NULL)
    {
        int32_t index;
        if (is_email(token))
            index = find_contact(address_book, count_contact, NULL, token);
        else
            index = find_contact(address_book, count_contact, token, NULL);

        if (index == INDEX_NOT_SET)
            printf("WARNING: %s not found in address_book\n", token);
        else
        {
            uint8_t found = 0;
            for (uint8_t i = 0; i < group.count; ++i)
            {
                if (group.index[i] == (uint16_t)index)
                {
                    group.index[i] = group.index[--group.count];
                    found = change = 1;
                    break;
                }
            }
            if (!found)
                printf("WARNING: %s not found in %s group\n", token, group.name);
        }
        token = strtok(NULL, ",");
    }

    if (!change)
        return;

    DEBUG_PRINT("new group added group.name: %s, %hhu\n", group.name, group.count);

    if (edit_data_chunk((void*)&group, group_index))
    {
        printf("Group %s sucessfully updated\n", group.name);
        _print_group(group, address_book);
    }
}





void delete_group(Contact* address_book, const uint32_t count_contact, const uint32_t group_index)
{
    if (group_index == count_contact -1)
    {
        if (write_new_file(address_book, count_contact -1))
            printf("Group sucessfully deleted\n");
        return;
    }

    const uint32_t old_index = count_contact -1;

    /* if the last entry is a contact, adjust groups preparing for the move */
    if (address_book[count_contact -1].name[0] != '\0')
        for (uint32_t i = 0; i < count_contact -1; ++i)
        {
            if (address_book[i].name[0] == '\0')
            {
                Group group;
                memcpy(&group, address_book + i, sizeof(Group));
                for (uint8_t k = 0; k < group.count; ++k)
                {
                    if (group.index[k] == old_index)
                        group.index[k] = group_index;
                }
                memcpy(address_book + i, &group, sizeof(group));
            }
        }
    memcpy(address_book + group_index, address_book + old_index, CHUCK_SIZE);

    if (write_new_file(address_book, old_index))
        printf("Group sucessfully deleted\n");

}

uint8_t edit_group_logic(const char* group, const char* csv_adds, const uint8_t state)
{
    uint32_t count;
    Contact* address_book = read_contact_list(&count);
    if (!address_book)
        return RETURN_CODE_1;

    uint32_t index;
    if (group_exists(address_book, count, &index, group))
    {
        switch (state)
        {
        case GROUP_ADD:
            if (csv_adds == NULL)
            {
                printf("ERROR - group already created and contact adds/remove is NULL\n");
                free(address_book);
                return RETURN_CODE_1;
            }
            else
            {
                edit_group_contacts(address_book, count, index, (char*)csv_adds);
                free(address_book);
                return RETURN_CODE_0;
            }
        case GROUP_REMOVE:
            remove_group_contacts(address_book, count, index, (char*)csv_adds);
            free(address_book);
            return RETURN_CODE_0;
        case GROUP_DELETE:
            delete_group(address_book, count, index);
            free(address_book);
            return RETURN_CODE_0;
        }
    }
    if (state == GROUP_ADD)
    {
        if (add_group(address_book, count, group, (char*)csv_adds))
        {
            free(address_book);
            return RETURN_CODE_0;
        }
        else
        {
            free(address_book);
            return RETURN_CODE_1;
        }
    }

    printf("ERROR: group (%s) not found\n", group);
    free(address_book);
    return RETURN_CODE_1;

}

static inline uint8_t wildcard_string_hit(char* string, char* input)
{
    uint8_t str_len = strlen(string);
    uint8_t inp_len = strlen(input);

    DEBUG_PRINT("%s st: %hhu, %s in: %hhu\n", string, str_len, input, inp_len);
    for (uint8_t i = 0; i <= str_len - inp_len; ++i)
    {
        if (string[i] == input[0])
        {
            uint8_t check = 1;
            for (uint8_t k = 1, j = i +1; k < inp_len; )
            {
                printf("He\n");
                if (string[j++] != input[k++])
                {
                    check = 0;
                    break;
                }
            }
            if (check)
                return TRUE;
        }
    }
    return FALSE;
}

uint8_t wildcard_search(char* input)
{
    uint32_t count;
    Contact* address_book = read_contact_list(&count);
    if (!address_book)
        return RETURN_CODE_1;

    for (uint32_t i = 0; i < count; ++i)
    {
        if (address_book[i].name[0] == '\0')
        {
            Group g;
            memcpy(&g, address_book + i, sizeof(Group));
            if (wildcard_string_hit(g.name, input))
                _print_group(g, address_book);
        }
        else
        {
            Contact c;
            memcpy(&c, address_book + i, sizeof(Contact));
            if (wildcard_string_hit(c.name, input))
                print_contact(c);
            else if (wildcard_string_hit(c.email, input))
                print_contact(c);
        }
    }

    return RETURN_CODE_0;
}

int main(int argc, char* argv[])
{
    Program_Flags flags = {0};
    if (!set_flags(&flags, argc, argv, EXPECTING_UNKNOWN))
        return RETURN_CODE_1;

    if (is_flag_set(&flags, FLAG_SEARCH))
    {
        if (flags.unknown_arg_count < 1)
        {
            printf("ERROR - no [search] input\n");
            return RETURN_CODE_1;
        }
        return wildcard_search(flags.unknown_arg[0]);
    }
    else if (is_flag_set(&flags, FLAG_ADD))
    {
        if (is_flag_set(&flags, FLAG_GROUP))
        {
            if (flags.unknown_arg_count < 1)
            {
                printf("ERROR - invalid number of args, only [group] [*email]\n");
                return RETURN_CODE_1;
            }
            return edit_group_logic(flags.unknown_arg[0], flags.unknown_arg_count > 1 ? flags.unknown_arg[1] : NULL, GROUP_ADD);
        }
        else if (flags.unknown_arg_count != 2)
        {
            printf("ERROR - invalid number of args, only [name] [email]\n");
            return RETURN_CODE_1;
        }

        return add_contact(flags.unknown_arg[0], flags.unknown_arg[1]);
    }
    else if (is_flag_set(&flags, FLAG_REMOVE) && is_flag_set(&flags, FLAG_GROUP))
    {
        if (flags.unknown_arg_count != 2)
        {
            printf("ERROR - invalid number of args, only [group] [contact1,contact2...]\n");
            return RETURN_CODE_1;
        }
        return edit_group_logic(flags.unknown_arg[0], flags.unknown_arg[1], GROUP_REMOVE);
    }
    else if (is_flag_set(&flags, FLAG_DELETE))
    {
        if (flags.unknown_arg_count < 1)
        {
            printf("ERROR - invalid number of args, [name/email or group]\n");
            return RETURN_CODE_1;
        }
        if (is_flag_set(&flags, FLAG_GROUP))
            return edit_group_logic(flags.unknown_arg[0], NULL, GROUP_DELETE);
        else
            return delete_contact(flags.unknown_arg[0]);
    }
    else if (is_flag_set(&flags, FLAG_PRINT_ALL))
    {
        print_all();
        return RETURN_CODE_0;
    }
    else
    {
        printf("Error invalid args, --help for info\n");
        return RETURN_CODE_1;
    }
}
