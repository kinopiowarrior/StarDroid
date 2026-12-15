#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <type_traits>
#include "game_types.h"
#include "iterator_helpers110.h"
using namespace bwgame;
static unsigned checks110=0;
static void need110(bool ok,const char* why){++checks110;if(!ok)throw std::runtime_error(why);}
int main(){try{
 using V=static_vector<unit_id,12>;using I=V::iterator;using C=V::const_iterator;
 static_assert(std::is_same_v<decltype(std::declval<C>()+1),C>);
 static_assert(std::is_same_v<decltype(std::declval<C>()-1),C>);
 static_assert(std::is_same_v<decltype(std::declval<C>()[0]),const unit_id&>);
 static_assert(std::is_same_v<decltype(std::declval<I>()[0]),unit_id&>);
 for(unsigned repeat=0;repeat<100;++repeat)for(size_t count=0;count<=12;++count)for(size_t gap=0;gap<=count;++gap){
  V group;for(size_t n=0;n<count;++n)group.push_back(unit_id(n==gap?0:uint32_t(n+1)));
  const auto& read=group;auto begin=read.begin();const auto prefix=iterator_helpers110::control_group_prefix109(read);
  need110(prefix==gap,"Authored group prefix crossed first zero");
  const auto end=begin+ptrdiff_t(prefix);need110(begin==read.begin(),"Iterator + mutated its origin");need110(end-begin==ptrdiff_t(prefix),"Const addition distance differs");need110(end-ptrdiff_t(prefix)==begin,"Const subtraction differs");
  size_t seen=0;for(auto id:make_iterators_range(read.begin(),read.begin()+prefix)){need110(id.raw_value==seen+1,"Control group range read beyond sparse prefix");++seen;}
  need110(seen==prefix,"Control group range length differs");
  for(size_t n=0;n<count;++n){need110(&read.begin()[ptrdiff_t(n)]==&read[n],"Const subscript reference differs");need110(&group.begin()[ptrdiff_t(n)]==&group[n],"Mutable subscript reference differs");}
  if(count){auto last=read.end()-1;need110(last->raw_value==read.back().raw_value,"Backwards const iterator differs");}
 }
 V sparse;iterator_helpers110::control_group_put109(sparse,3,unit_id(99));need110(sparse.size()==4&&iterator_helpers110::control_group_prefix109(sparse)==0,"Sparse authored write lost holes");
 for(size_t i=0;i<3;++i)iterator_helpers110::control_group_put109(sparse,i,unit_id(uint32_t(i+1)));
 need110(iterator_helpers110::control_group_prefix109(sparse)==4,"Filling authored prefix did not expose suffix");
 iterator_helpers110::control_group_put109(sparse,3,unit_id{});need110(sparse.size()==3,"Trailing zero was not trimmed");
 static_vector<int,12> values;for(int i=11;i>=0;--i)values.push_back(i);std::sort(values.begin(),values.end());for(int i=0;i<12;++i)need110(values.begin()[i]==i,"Integer iterator subscript/sort failed");
 int a=1,b=2;static_vector<int*,12> pointers;pointers.push_back(&a);const auto& fixed=pointers;need110(fixed.begin()[0]==&a,"Pointer const iterator returned pointee");pointers.begin()[0]=&b;need110(pointers[0]==&b,"Pointer mutable iterator did not return reference");
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks110<<",\"productionPrefixHelpers\":true,\"emptyAndSparseGroups\":true}\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
