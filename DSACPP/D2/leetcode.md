# two sum

#### wrong one (two pointer, failed unsorted array)

```

class Solution {
public:
    vector<int> twoSum(vector<int>& nums, int target) {
        int size = nums.size();
        int left = 0;
        int right = size - 1;

        while (left < right) {
            if (nums[left] + nums[right] == target){
                return {left,right};
            } else if (nums[left] + nums[right] > target){
                right--;
                continue;
            } else if (nums[left] + nums[right] < target){
                left++;
                continue;
            }
            return {};
        }
       return {};
    }
};
```

#### hash map, difference lookup

```
class Solution {
public:
    vector<int> twoSum(vector<int>& nums, int target) {
        unordered_map<int, int> hey;
        for (int current = 0; current < nums.size(); current++) {
            if (hey.find(nums[current]) != hey.end()) {
                return {hey[nums[current]], current};
            }
            int anticipated = target - nums[current];
            hey[anticipated] = current;
        }
        return {};
    }
};
```


