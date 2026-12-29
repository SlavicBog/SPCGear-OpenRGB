#include "MouseConfig.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace MouseConfig;
 Profile p(131);p[0]=4;p[1]=0x11;p[54]=0x41;p[53]=2;p[10]=4;
 auto target=p;target[53]=6;
 unsigned backups=0,writes=0,reads=0;
 bool backupOK=true,writeOK=true,readOK=true;auto readback=target;
 auto backup=[&](const Profile& b){++backups;assert(equal(b,p));return backupOK;};
 auto write=[&](const Profile& b){++writes;assert(equal(b,target));return writeOK;};
 auto read=[&](Profile& q){++reads;q=readback;return readOK;};
 auto run=[&](const Profile& q){backups=writes=reads=0;return commit(p,q,backup,write,read);};
 assert(run(p)==Result::Unchanged&&!backups&&!writes&&!reads);
 auto bad=target;bad[10]=1;assert(run(bad)==Result::ProtectedMismatch&&!backups&&!writes&&!reads);
 backupOK=false;assert(run(target)==Result::BackupFailed&&backups==1&&!writes&&!reads);
 backupOK=true;writeOK=false;assert(run(target)==Result::WriteFailed&&backups==1&&writes==1&&!reads);
 writeOK=true;readOK=false;assert(run(target)==Result::VerifyFailed&&backups==1&&writes==1&&reads==1);
 readOK=true;readback[10]=1;assert(run(target)==Result::VerifyFailed&&writes==1&&reads==1);
 readback=target;readback[3]=0x7b;assert(run(target)==Result::Saved&&writes==1&&reads==1);
 std::cout<<"Commit: unchanged, protected bytes, failed backup/write/read, mismatched and successful readback passed\n";
}
