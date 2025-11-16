/*
 * Copyright (c) 2025 Amir Czwink (amir130@hotmail.de)
 *
 * This file is part of exedump.
 *
 * exedump is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * exedump is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with exedump.  If not, see <http://www.gnu.org/licenses/>.
 */
#include <StdXX.hpp>
using namespace StdXX;

class ResourcesTable
{
	struct TreePath
	{
		uint8 level;
		uint32 type;
		uint32 id;
		uint32 lang;
	};
public:
	//Constructor
	inline ResourcesTable(uint32 baseAddress, SeekableInputStream& inputStream) : baseAddress(baseAddress)
	{
		this->ReadTable({ .level = Unsigned<uint8>::Max() }, inputStream);
	}

	//Properties
	inline const BinaryTreeMap<uint32, String>& StringTable() const
	{
		return this->stringTable;
	}

private:
	//State
	uint32 baseAddress;
	BinaryTreeMap<uint32, String> stringTable;

	//Methods
	void ReadDataEntry(const TreePath& parent, SeekableInputStream& inputStream);
	void ReadStringTable(uint32 baseStringId, InputStream& inputStream);
	void ReadTable(const TreePath& parent, SeekableInputStream& inputStream);
	void SetIdInTreePath(uint32 id, TreePath& treePath) const;
};