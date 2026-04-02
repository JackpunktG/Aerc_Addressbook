#ifndef ARG
#define ARG(flag, arg_string, abbr, ...) {(uint8_t*)(arg_string), sizeof(arg_string) -1, (abbr), __VA_ARGS__},
#define ARG_INFO(info_string)  sizeof(info_string) -1, (uint8_t*)(info_string),
#define ARG_ABBR_NO 0
#endif

/* ===============================================================
   Add your args here, with the syntax: *optional
   ARG(flag, "trigger_input_string", 'char' for single char trigger input(abbr.) / 0 for not used, *ARG_INFO("flag help page info"))
   the below and examples, replace them with your flags of choice
   ==============================================================*/
ARG(FLAG_SEARCH, "--search", 's', ARG_INFO("wildcard searching of address book basic on the input string, matching name / email or group, printing all matches to std-out"))
ARG(FLAG_ADD, "--add", 'a', ARG_INFO("add a new contact to the address book, name can be a maximum of 31 char, and email will be checked for a '@' symbol. No ',' are allowed in either name or email\n\tusage: -a [name] [email]"))
ARG(FLAG_GROUP, "--group", 'g', ARG_INFO("an additional flag to be used with the FLAG_ADD, with turn the state to inputing either a new group if none found with the same name, or add addition contacts to an existing group\n\tusage: -ag [group], [contact1,contact2,...]\ncontacts can either be names or email addresses"))
ARG(FLAG_REMOVE, "--remove", 'r', ARG_INFO("removes a contact from a group, must be used with the FLAG_GROUP\n\tusage: -gr [group] [contact1,contact2,...]"))
ARG(FLAG_DELETE, "--delete", 'd', ARG_INFO("deletes either a contact or group with FLAG_GROUP\n\t"))
ARG(FLAG_PRINT_ALL, "--print_all", ARG_ABBR_NO, ARG_INFO("prints complete address book"))

#undef ARG_ABBR_NO
#undef ARG_INFO
#undef ARG
